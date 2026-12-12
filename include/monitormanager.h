#pragma once

#include <mutex>
#include <vector>
#include "monitor.h"

// owns the list of monitors and the mutex the scheduler thread and the menu take turns on
class MonitorManager {
public:
    void add(Monitor m);
    void remove(int index);
    Monitor& get(int index);
    int size();
    void lock();
    void unlock();

private:
    std::vector<Monitor> monitors;
    std::mutex mutex;
};
