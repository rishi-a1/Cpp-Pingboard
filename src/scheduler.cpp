#include <httplib.h>

#include "scheduler.h"
#include "store.h"
#include <chrono>
#include <ctime>
#include <iostream>
#include <thread>
#include <unistd.h>

std::mutex monitorsMutex;
bool schedulerStarted = false;
bool paused = false;

void checkMonitor(Monitor& m) {
    std::string url = m.getUrl();

    // splitting the url into the host and the path to work with them separately
    std::string host = url;
    std::string path = "/";
    int hostStart = url.find("://") + 3;
    int slash = url.find("/", hostStart);
    if (slash != -1) {
        host = url.substr(0, slash);
        path = url.substr(slash);
    }
    // making a client in the library
    httplib::Client client(host);
    client.set_connection_timeout(5);
    client.set_read_timeout(10);
    client.set_follow_location(true);

    // using auto to aauto cast to the type returned by chrono which tracks time
    auto startTime = std::chrono::steady_clock::now();
    // this is a response from the server that has all the regular properties of a http response
    // this includes status, headers, body etc
    httplib::Result result = client.Get(path);
    auto endTime = std::chrono::steady_clock::now();
    int latencyMs = (int)std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();

    bool reachable = false;
    if (result) {
        if (result->status < 400) {
            reachable = true;
        }
    }

    m.recordCheck(reachable, latencyMs);
    logCheck(m, latencyMs);
}

// runs forever in the background and checks whichever monitors are due
// - sometimes results in 404 when a website has deep bot protection but the time limit
// can usually be adjusted to make up for that
void schedulerLoop(std::vector<Monitor>* monitors) {
    while (true) {
        monitorsMutex.lock();
        if (!paused) {
            bool checkedAny = false;
            for (int i = 0; i < (int)monitors->size(); i++) {
                if (monitors->at(i).isDue()) {
                    checkMonitor(monitors->at(i));
                    checkedAny = true;
                }
            }
            if (checkedAny) saveData(*monitors);
        }
        monitorsMutex.unlock();
        sleep(1);
    }
}

void startScheduler(std::vector<Monitor>& monitors) {
    if (schedulerStarted) return;
    std::thread t(schedulerLoop, &monitors);
    t.detach();
    schedulerStarted = true;
}

bool isSchedulerStarted() { return schedulerStarted; }

void togglePause() {
    monitorsMutex.lock();
    paused = !paused;
    monitorsMutex.unlock();
}

bool isPaused() { return paused; }
