#pragma once

#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "alerts.h"
#include "checkresult.h"
#include "monitor.h"
#include "monitormanager.h"

using json = nlohmann::json;

class Store {
public:
    void load(MonitorManager& mm);
    void save(MonitorManager& mm);
    void logCheck(Monitor& m, CheckResult r);
    std::vector<json> recordsFor(const std::string& name);
    void logAlert(Alert a);

private:
    std::string dataFile = "data/pingboard.json";
    json history = json::array();
};
