#pragma once

#include <cctype>
#include <ctime>
#include <string>

enum Status { PENDING, UP, DOWN, DEGRADED };

inline std::string statusToString(Status s) {
    if (s == UP) return "up";
    if (s == DOWN) return "down";
    if (s == DEGRADED) return "degraded";
    return "pending";
}

class Monitor {
public:
    Monitor(std::string name, std::string url, int intervalSeconds = 90, int latencyThresholdMs = 800) {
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

    std::string getName() const { return name; }
    std::string getUrl() const { return url; }
    int getIntervalSeconds() const { return intervalSeconds; }
    int getLatencyThresholdMs() const { return latencyThresholdMs; }
    bool isActive() const { return active; }
    Status getStatus() const { return status; }
    time_t getLastCheckedAt() const { return lastCheckedAt; }
    time_t getCreatedAt() const { return createdAt; }

    void setName(std::string newName) {
        name = trim(newName);
        if (name.size() > 60) {
            name = name.substr(0, 60);
        }
    }

    void setUrl(std::string newUrl) {
        url = trim(newUrl);
    }

    void setIntervalSeconds(int seconds) {
        if (seconds < 75) {
            seconds = 75;
        }
        intervalSeconds = seconds;
    }

    void setLatencyThresholdMs(int ms) {
        if (ms < 50) {
            ms = 50;
        }
        latencyThresholdMs = ms;
    }

    void setActive(bool isOn) {
        active = isOn;
    }

    // call after each check; slow responses count as degraded
    void recordCheck(bool reachable, int latencyMs) {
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

    bool isDue() const {
        if (!active) return false;
        if (!hasBeenChecked) return true;
        time_t now = time(nullptr);
        return now - lastCheckedAt >= intervalSeconds;
    }

private:
    std::string trim(std::string s) {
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

    std::string name;
    std::string url;
    int intervalSeconds;
    int latencyThresholdMs;
    bool active;
    Status status;
    bool hasBeenChecked;
    time_t lastCheckedAt;
    time_t createdAt;
};
