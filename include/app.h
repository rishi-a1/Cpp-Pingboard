#pragma once

#include "alerts.h"
#include "monitormanager.h"
#include "scheduler.h"
#include "store.h"
#include "user.h"
#include "usermanager.h"

// the whole program: owns the managers and runs the menu
class App {
public:
    App();
    int run();

private:
    User* current = nullptr;
    UserManager users;
    MonitorManager monitors;
    Store store;
    AlertEngine alerts;
    Scheduler scheduler;

    void addMonitor();
    void editMonitor();
    void showDashboard();
    void showReport();
    void manageAlertRules();
};
