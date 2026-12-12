#include "alerts.h"

#include <ctime>
#include <iostream>

// called after every check, returns the alerts but does not print or save them
std::vector<Alert> AlertEngine::evaluate(Monitor& m, CheckResult r) {
    std::vector<Alert> alerts;
    std::string now = std::to_string((long)time(nullptr));

    if (m.getConsecutiveFailures() == m.getFailuresBeforeAlert()) {
        alerts.push_back({m.getName(), now, "down for " + std::to_string(m.getFailuresBeforeAlert())
                                                + " checks in a row"});
    }
    if (m.getStatus() == DEGRADED) {
        alerts.push_back({m.getName(), now, "slow response, " + std::to_string(r.latencyMs)
                                                + " ms (limit " + std::to_string(m.getLatencyThresholdMs()) + " ms)"});
    }
    return alerts;
}

// prints the alert
void AlertEngine::notify(Alert a) {
    std::cout << "\n[ALERT] " << a.monitorName << ": " << a.reason << "\n";
}
