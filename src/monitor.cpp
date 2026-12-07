#include "monitor.h"
#include <cctype>

std::string statusToString(Status s) {
    if (s == UP) return "up";
    if (s == DOWN) return "down";
    if (s == DEGRADED) return "degraded";
    return "pending";
}

Monitor::Monitor(std::string name, std::string url, int intervalSeconds, int latencyThresholdMs) {
    setName(name);
    setUrl(url);
    setIntervalSeconds(intervalSeconds);
    setLatencyThresholdMs(latencyThresholdMs);
    active = true;
    status = PENDING;
    hasBeenChecked = false;
    lastCheckedAt = 0;
    createdAt = time(nullptr);
}

std::string Monitor::getName() const { return name; }
std::string Monitor::getUrl() const { return url; }
int Monitor::getIntervalSeconds() const { return intervalSeconds; }
int Monitor::getLatencyThresholdMs() const { return latencyThresholdMs; }
bool Monitor::isActive() const { return active; }
Status Monitor::getStatus() const { return status; }
time_t Monitor::getLastCheckedAt() const { return lastCheckedAt; }
time_t Monitor::getCreatedAt() const { return createdAt; }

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

// call after each check; slow responses count as degraded
void Monitor::recordCheck(bool reachable, int latencyMs) {
    if (!reachable) {
        status = DOWN;
    } else if (latencyMs > latencyThresholdMs) {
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