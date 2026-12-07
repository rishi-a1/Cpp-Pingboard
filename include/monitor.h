#pragma once

#include <ctime>
#include <string>

enum Status { PENDING, UP, DOWN, DEGRADED };

std::string statusToString(Status s);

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

    void setName(std::string newName);
    void setUrl(std::string newUrl);
    void setIntervalSeconds(int seconds);
    void setLatencyThresholdMs(int ms);
    void setActive(bool isOn);

    void recordCheck(bool reachable, int latencyMs);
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
};