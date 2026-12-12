#include "monitormanager.h"

void MonitorManager::add(Monitor m) {
    monitors.push_back(m);
}

void MonitorManager::remove(int index) {
    monitors.erase(monitors.begin() + index);
}

Monitor& MonitorManager::get(int index) {
    return monitors[index];
}

int MonitorManager::size() {
    return (int)monitors.size();
}

void MonitorManager::lock() {
    mutex.lock();
}

void MonitorManager::unlock() {
    mutex.unlock();
}
