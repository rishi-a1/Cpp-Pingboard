#include <httplib.h>

#include "scheduler.h"
#include <chrono>
#include <ctime>
#include <iostream>
#include <unistd.h>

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
    std::cout << "[" << m.getName() << "] " << statusToString(m.getStatus())
              << " (" << latencyMs << " ms)\n";
}

// a function that takes all the monitors and routinely makes the get requests from their
// addresses - sometimes results in 404 when a website has deep bot prtection but the time limit
// can usually be adjusted to make up for that
void runScheduler(std::vector<Monitor>& monitors, int minutes) {
    time_t stopTime = time(nullptr) + minutes * 60;

    while (time(nullptr) < stopTime) {
        for (int i = 0; i < (int)monitors.size(); i++) {
            if (monitors[i].isDue()) {
                checkMonitor(monitors[i]);
            }
        }
        sleep(1);
    }
}
