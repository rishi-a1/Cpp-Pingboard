#pragma once

#include <memory>
#include <string>
#include "monitor.h"

struct CheckResult {
    bool reachable;
    int latencyMs;
    std::string error;
};

class Check {
public:
    virtual ~Check() = default;
    virtual CheckResult run(Monitor& m) = 0;
    static std::unique_ptr<Check> create(CheckType type);
};

class HttpCheck : public Check {
public:
    CheckResult run(Monitor& m) override;
};

// same request as http, the tcp rule is inside HttpCheck::run
class TcpCheck : public HttpCheck {
};

class DnsCheck : public Check {
public:
    CheckResult run(Monitor& m) override;
};
