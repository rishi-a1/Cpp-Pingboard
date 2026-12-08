#include <httplib.h>

#include "scheduler.h"
#include "store.h"
#include "alerts.h"
#include <chrono>
#include <ctime>
#include <iostream>
#include <netdb.h>
#include <thread>
#include <unistd.h>

std::mutex monitorsMutex;
bool schedulerStarted = false;
bool paused = false;

// saves the result of one check and raises alerts if needed
void finishCheck(Monitor& m, bool reachable, int latencyMs, const std::string& error) {
    m.recordCheck(reachable, latencyMs);
    logCheck(m, latencyMs, error);
    checkAlerts(m, latencyMs);
}

// dns check: only looks up the hostname, no connection
void checkDns(Monitor& m) {
    std::string host = m.getUrl();
    host = host.substr(host.find("://") + 3);
    int slash = host.find("/");
    if (slash != -1) host = host.substr(0, slash);
    int colon = host.find(":");
    if (colon != -1) host = host.substr(0, colon);

    auto startTime = std::chrono::steady_clock::now();
    struct addrinfo* info = nullptr;
    int code = getaddrinfo(host.c_str(), nullptr, nullptr, &info);
    auto endTime = std::chrono::steady_clock::now();
    int latencyMs = (int)std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
    if (info) freeaddrinfo(info);

    std::string error = "";
    if (code != 0) error = gai_strerror(code);
    finishCheck(m, code == 0, latencyMs, error);
}

void checkMonitor(Monitor& m) {
    if (m.getCheckType() == DNS) {
        checkDns(m);
        return;
    }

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
    client.set_connection_timeout(m.getTimeoutSeconds());
    client.set_read_timeout(m.getTimeoutSeconds());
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

    std::string error = "";
    if (!result) {
        error = httplib::to_string(result.error());
    } else if (result->status >= 400) {
        error = "HTTP " + std::to_string(result->status);
    }

    // tcp check: any answer from the port counts, even if it is not http
    if (m.getCheckType() == TCP && !result) {
        reachable = result.error() != httplib::Error::Connection
                 && result.error() != httplib::Error::ConnectionTimeout;
        if (reachable) error = "";
    }

    finishCheck(m, reachable, latencyMs, error);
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
