#include "monitor.h"
#include "check.h"
#include <cctype>

std::string statusToString(Status s) {
    if (s == UP) return "up";
    if (s == DOWN) return "down";
    if (s == DEGRADED) return "degraded";
    return "unknown";
}

std::string checkTypeToString(CheckType t) {
    if (t == TCP) return "tcp";
    if (t == DNS) return "dns";
    return "http";
}

Monitor::Monitor(std::string name, std::string url, int intervalSeconds, int latencyThresholdMs) {
    setName(name);
    setUrl(url);
    setIntervalSeconds(intervalSeconds);
    setLatencyThresholdMs(latencyThresholdMs);
    active = true;
    status = UNKNOWN;
    hasBeenChecked = false;
    lastCheckedAt = 0;
    createdAt = time(nullptr);
    checkType = HTTP;
    timeoutSeconds = 10;
    failuresBeforeAlert = 3;
    consecutiveFailures = 0;
}

std::string Monitor::getName() const { return name; }
std::string Monitor::getUrl() const { return url; }
int Monitor::getIntervalSeconds() const { return intervalSeconds; }
int Monitor::getLatencyThresholdMs() const { return latencyThresholdMs; }
bool Monitor::isActive() const { return active; }
Status Monitor::getStatus() const { return status; }
time_t Monitor::getLastCheckedAt() const { return lastCheckedAt; }
time_t Monitor::getCreatedAt() const { return createdAt; }
CheckType Monitor::getCheckType() const { return checkType; }
int Monitor::getTimeoutSeconds() const { return timeoutSeconds; }
int Monitor::getFailuresBeforeAlert() const { return failuresBeforeAlert; }
int Monitor::getConsecutiveFailures() const { return consecutiveFailures; }

void Monitor::setName(std::string newName) {
    name = trim(newName);
    if (name.size() > 60) {
        name = name.substr(0, 60);
    }
}

void Monitor::setUrl(std::string newUrl) {
    url = trim(newUrl);
}

void Monitor::setIntervalSeconds(int seconds) {
    if (seconds < 75) {
        seconds = 75;
    }
    intervalSeconds = seconds;
}

void Monitor::setLatencyThresholdMs(int ms) {
    if (ms < 50) {
        ms = 50;
    }
    latencyThresholdMs = ms;
}

void Monitor::setActive(bool isOn) {
    active = isOn;
}

void Monitor::setCheckType(CheckType type) {
    checkType = type;
}

void Monitor::setTimeoutSeconds(int seconds) {
    if (seconds < 1) seconds = 1;
    if (seconds > 30) seconds = 30;
    timeoutSeconds = seconds;
}

void Monitor::setFailuresBeforeAlert(int count) {
    if (count < 1) count = 1;
    failuresBeforeAlert = count;
}

// call after each check; slow responses count as degraded
void Monitor::recordCheck(CheckResult r) {
    if (r.reachable) consecutiveFailures = 0;
    else consecutiveFailures++;
    if (!r.reachable) {
        status = DOWN;
    } else if (r.latencyMs > latencyThresholdMs) {
        status = DEGRADED;
    } else {
        status = UP;
    }
    hasBeenChecked = true;
    lastCheckedAt = time(nullptr);
}

bool Monitor::isDue() const {
    if (!active) return false;
    if (!hasBeenChecked) return true;
    time_t now = time(nullptr);
    return now - lastCheckedAt >= intervalSeconds;
}

void Monitor::restore(Status savedStatus, long savedLastCheckedAt, long savedCreatedAt) {
    status = savedStatus;
    lastCheckedAt = savedLastCheckedAt;
    createdAt = savedCreatedAt;
    hasBeenChecked = (savedLastCheckedAt != 0);
}

std::string Monitor::trim(std::string s) {
    int start = 0;
    while (start < (int)s.size() && isspace(s[start])) {
        start++;
    }
    int end = (int)s.size() - 1;
    while (end >= start && isspace(s[end])) {
        end--;
    }
    return s.substr(start, end - start + 1);
}