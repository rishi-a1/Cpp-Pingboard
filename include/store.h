#pragma once

#include <vector>
#include "monitor.h"

void loadData(std::vector<Monitor>& monitors);
void saveData(std::vector<Monitor>& monitors);
void logCheck(Monitor& m, int latencyMs, const std::string& error);
void printReport(const std::string& name);
