#pragma once

#include <string>

// what Check::run() returns for one check
struct CheckResult {
    bool reachable;
    int latencyMs;
    std::string error;
};
