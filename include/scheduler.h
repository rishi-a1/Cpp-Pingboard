#pragma once

#include <mutex>
#include <vector>
#include "monitor.h"

// lock this before changing the monitors from main
extern std::mutex monitorsMutex;

void checkMonitor(Monitor& m);
void startScheduler(std::vector<Monitor>& monitors);
bool isSchedulerStarted();
void togglePause();
bool isPaused();
