#pragma once

#include "alerts.h"
#include "monitormanager.h"
#include "store.h"

class Scheduler {
public:
    Scheduler(MonitorManager& mm, Store& st, AlertEngine& ae);

    void start();
    void togglePause();
    bool isPaused();

private:
    void checkMonitor(Monitor& m);

    MonitorManager& mm;
    Store& st;
    AlertEngine& ae;
    bool paused;
    bool started;
};
