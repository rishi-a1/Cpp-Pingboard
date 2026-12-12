#pragma once

#include <string>
#include <vector>
#include "check.h"
#include "monitor.h"

struct Alert {
    std::string monitorName;
    std::string time;
    std::string reason;
};

class AlertEngine {
public:
    std::vector<Alert> evaluate(Monitor& m, CheckResult r);
    void notify(Alert a);
};
