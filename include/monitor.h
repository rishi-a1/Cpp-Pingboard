#pragma once

#include <ctime>
#include <string>

enum Status { UNKNOWN, UP, DOWN, DEGRADED };
enum CheckType { HTTP, TCP, DNS };

std::string statusToString(Status s);
std::string checkTypeToString(CheckType t);

// defined in check.h (check.h includes this file, so it can't be included here)
struct CheckResult;

class Monitor {
public:
    Monitor(std::string name, std::string url,
            int intervalSeconds = 90, int latencyThresholdMs = 800);

    std::string getName() const;
    std::string getUrl() const;
    int getIntervalSeconds() const;
    int getLatencyThresholdMs() const;
    bool isActive() const;
    Status getStatus() const;
    time_t getLastCheckedAt() const;
    time_t getCreatedAt() const;
    CheckType getCheckType() const;
    int getTimeoutSeconds() const;
    int getFailuresBeforeAlert() const;
    int getConsecutiveFailures() const;

    void setName(std::string newName);
    void setUrl(std::string newUrl);
    void setIntervalSeconds(int seconds);
    void setLatencyThresholdMs(int ms);
    void setActive(bool isOn);
    void setCheckType(CheckType type);
    void setTimeoutSeconds(int seconds);
    void setFailuresBeforeAlert(int count);

    void recordCheck(CheckResult r);
    bool isDue() const;
    void restore(Status savedStatus, long savedLastCheckedAt, long savedCreatedAt);

private:
    std::string trim(std::string s);

    std::string name;
    std::string url;
    int intervalSeconds;
    int latencyThresholdMs;
    bool active;
    Status status;
    bool hasBeenChecked;
    time_t lastCheckedAt;
    time_t createdAt;
    CheckType checkType;
    int timeoutSeconds;
    int failuresBeforeAlert;
    int consecutiveFailures;
};