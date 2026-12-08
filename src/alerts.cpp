#include "alerts.h"

#include <ctime>
#include <fstream>
#include <iostream>
#include <string>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

const std::string ALERTS_FILE = "data/alerts.json";

// prints the alert and adds it to data/alerts.json
static void raiseAlert(const Monitor& m, const std::string& reason) {
    std::cout << "\n[ALERT] " << m.getName() << ": " << reason << "\n";

    json alerts = json::array();
    std::ifstream in(ALERTS_FILE);
    if (in.is_open()) {
        try {
            in >> alerts;
        } catch (...) {
            alerts = json::array();
        }
    }
    in.close();

    json entry;
    entry["monitor"] = m.getName();
    entry["time"] = (long)time(nullptr);
    entry["reason"] = reason;
    alerts.push_back(entry);

    std::ofstream out(ALERTS_FILE);
    out << alerts.dump(2);
}

// called after every check
void checkAlerts(Monitor& m, int latencyMs) {
    if (m.getConsecutiveFailures() == m.getFailuresBeforeAlert()) {
        raiseAlert(m, "down for " + std::to_string(m.getFailuresBeforeAlert())
                          + " checks in a row");
    }
    if (m.getStatus() == DEGRADED) {
        raiseAlert(m, "slow response, " + std::to_string(latencyMs)
                          + " ms (limit " + std::to_string(m.getLatencyThresholdMs()) + " ms)");
    }
}
