#include "store.h"

#include <fstream>
#include <iostream>
#include <string>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

const std::string DATA_FILE = "data/pingboard.json";
const int MAX_CHECKS = 5000;

json checks = json::array();

Status stringToStatus(std::string s) {
    if (s == "up") return UP;
    if (s == "down") return DOWN;
    if (s == "degraded") return DEGRADED;
    return UNKNOWN;
}

CheckType stringToCheckType(std::string s) {
    if (s == "tcp") return TCP;
    if (s == "dns") return DNS;
    return HTTP;
}

void loadData(std::vector<Monitor>& monitors) {
    std::ifstream file(DATA_FILE);
    if (!file.is_open()) return;

    json data;
    try {
        file >> data;
    } catch (...) {
        std::cout << "Could not read " << DATA_FILE << ", starting empty.\n";
        return;
    }

    for (int i = 0; i < (int)data["monitors"].size(); i++) {
        json item = data["monitors"][i];

        std::string name = item["name"];
        std::string url = item["url"];
        int interval = item["intervalSeconds"];
        int threshold = item["latencyThresholdMs"];
        bool active = item["active"];
        std::string status = item["status"];
        long lastCheckedAt = item["lastCheckedAt"];
        long createdAt = item["createdAt"];

        Monitor m(name, url, interval, threshold);
        m.setActive(active);
        m.setCheckType(stringToCheckType(item.value("checkType", "http")));
        m.setTimeoutSeconds(item.value("timeoutSeconds", 10));
        m.setFailuresBeforeAlert(item.value("failuresBeforeAlert", 3));
        m.restore(stringToStatus(status), lastCheckedAt, createdAt);
        monitors.push_back(m);
    }

    if (data.contains("checks")) {
        checks = data["checks"];
    }
}

void saveData(std::vector<Monitor>& monitors) {
    json data;
    data["monitors"] = json::array();

    for (int i = 0; i < (int)monitors.size(); i++) {
        json item;
        item["name"] = monitors[i].getName();
        item["url"] = monitors[i].getUrl();
        item["intervalSeconds"] = monitors[i].getIntervalSeconds();
        item["latencyThresholdMs"] = monitors[i].getLatencyThresholdMs();
        item["active"] = monitors[i].isActive();
        item["checkType"] = checkTypeToString(monitors[i].getCheckType());
        item["timeoutSeconds"] = monitors[i].getTimeoutSeconds();
        item["failuresBeforeAlert"] = monitors[i].getFailuresBeforeAlert();
        item["status"] = statusToString(monitors[i].getStatus());
        item["lastCheckedAt"] = (long)monitors[i].getLastCheckedAt();
        item["createdAt"] = (long)monitors[i].getCreatedAt();
        data["monitors"].push_back(item);
    }

    data["checks"] = checks;

    std::ofstream file(DATA_FILE);
    if (!file.is_open()) {
        std::cout << "Could not save to " << DATA_FILE << "\n";
        return;
    }
    file << data.dump(2);
}

void logCheck(Monitor& m, int latencyMs, const std::string& error) {
    json entry;
    entry["monitor"] = m.getName();
    entry["time"] = (long)m.getLastCheckedAt();
    entry["status"] = statusToString(m.getStatus());
    entry["latencyMs"] = latencyMs;
    entry["error"] = error;
    checks.push_back(entry);

    if ((int)checks.size() > MAX_CHECKS) {
        checks.erase(0);
    }
}


void printReport(const std::string& name) {
    int total = 0;
    int upCount = 0;
    int sumLatency = 0;
    int maxLatency = 0;

    for (int i = 0; i < (int)checks.size(); i++) {
        if (checks[i]["monitor"] != name) continue;

        total++;
        std::string status = checks[i]["status"];
        if (status == "up") upCount++;

        int latency = checks[i]["latencyMs"];
        sumLatency += latency;
        if (latency > maxLatency) maxLatency = latency;
    }

    if (total == 0) {
        std::cout << "No checks recorded yet.\n";
        return;
    }

    std::cout << "Report for " << name << "\n"
              << "  Checks: " << total << "\n"
              << "  Uptime: " << upCount * 100 / total << "%\n"
              << "  Average latency: " << sumLatency / total << " ms\n"
              << "  Slowest: " << maxLatency << " ms\n";

    std::cout << "  Recent checks:\n";
    int shown = 0;
    for (int i = (int)checks.size() - 1; i >= 0 && shown < 5; i--) {
        if (checks[i]["monitor"] != name) continue;

        time_t when = (time_t)(long)checks[i]["time"];
        char timeText[20];
        strftime(timeText, sizeof(timeText), "%H:%M:%S", localtime(&when));

        std::string status = checks[i]["status"];
        int latency = checks[i]["latencyMs"];
        std::string error = checks[i].value("error", "");

        std::cout << "    " << timeText << "  " << status << "  " << latency << " ms";
        if (!error.empty()) std::cout << "  (" << error << ")";
        std::cout << "\n";
        shown++;
    }
}