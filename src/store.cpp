#include "store.h"

#include <fstream>
#include <iostream>
#include <string>

const std::string ALERTS_FILE = "data/alerts.json";
const int MAX_CHECKS = 5000;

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

void Store::load(MonitorManager& mm) {
    std::ifstream file(dataFile);
    if (!file.is_open()) return;

    json data;
    try {
        file >> data;
    } catch (...) {
        std::cout << "Could not read " << dataFile << ", starting empty.\n";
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
        mm.add(m);
    }

    if (data.contains("checks")) {
        history = data["checks"];
    }
}

void Store::save(MonitorManager& mm) {
    json data;
    data["monitors"] = json::array();

    for (int i = 0; i < mm.size(); i++) {
        json item;
        item["name"] = mm.get(i).getName();
        item["url"] = mm.get(i).getUrl();
        item["intervalSeconds"] = mm.get(i).getIntervalSeconds();
        item["latencyThresholdMs"] = mm.get(i).getLatencyThresholdMs();
        item["active"] = mm.get(i).isActive();
        item["checkType"] = checkTypeToString(mm.get(i).getCheckType());
        item["timeoutSeconds"] = mm.get(i).getTimeoutSeconds();
        item["failuresBeforeAlert"] = mm.get(i).getFailuresBeforeAlert();
        item["status"] = statusToString(mm.get(i).getStatus());
        item["lastCheckedAt"] = (long)mm.get(i).getLastCheckedAt();
        item["createdAt"] = (long)mm.get(i).getCreatedAt();
        data["monitors"].push_back(item);
    }

    data["checks"] = history;

    std::ofstream file(dataFile);
    if (!file.is_open()) {
        std::cout << "Could not save to " << dataFile << "\n";
        return;
    }
    file << data.dump(2);
}

void Store::logCheck(Monitor& m, CheckResult r) {
    json entry;
    entry["monitor"] = m.getName();
    entry["time"] = (long)m.getLastCheckedAt();
    entry["status"] = statusToString(m.getStatus());
    entry["latencyMs"] = r.latencyMs;
    entry["error"] = r.error;
    history.push_back(entry);

    if ((int)history.size() > MAX_CHECKS) {
        history.erase(0);
    }
}

std::vector<json> Store::recordsFor(const std::string& name) {
    std::vector<json> records;
    for (int i = 0; i < (int)history.size(); i++) {
        if (history[i]["monitor"] == name) records.push_back(history[i]);
    }
    return records;
}

// adds the alert to data/alerts.json
void Store::logAlert(Alert a) {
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
    entry["monitor"] = a.monitorName;
    entry["time"] = a.time;
    entry["reason"] = a.reason;
    alerts.push_back(entry);

    std::ofstream out(ALERTS_FILE);
    out << alerts.dump(2);
}