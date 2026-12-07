#pragma once

#include <vector>
#include "monitor.h"

void checkMonitor(Monitor& m);
void runScheduler(std::vector<Monitor>& monitors, int minutes);
