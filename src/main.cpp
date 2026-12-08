#include <cstdlib>
#include <iostream>
#include <string>
#include <cctype>
#include <vector>
#include <ctime>

#include "monitor.h"
#include "scheduler.h"
#include "store.h"
#include "user.h"



std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        std::cout << "\nInput closed. Exiting.\n";
        std::exit(0);
    }
    return line;
}

int readChoice() {
    while (true) {
        std::string in = readLine("> ");
        if (in.empty()) continue;
        if (in.size() == 1 && in[0] >= '1' && in[0] <= '7') return in[0] - '0';
        std::cout << "Please enter a number from 1 to 7.\n";
    }
}


bool confirm(const std::string& question) {
    while (true) {
        std::string in = readLine(question + " (y/n): ");
        if (in == "y" || in == "Y") return true;
        if (in == "n" || in == "N") return false;
    }
}

bool isValidUrl(const std::string& url) {
    if ((url.rfind("http://", 0) == 0) || 
            url.rfind("https://", 0) == 0) return true;
    else return false;
}

std::string readUrl() {
    while (true) {
        std::string url = readLine("URL: ");
        if (isValidUrl(url)) return url;

        std::cout << "This is not a valid URL!\n";
        if (!confirm("Do you want to give another URL?")) return "";
    }
}

int readPositiveInt(const std::string& prompt, int low, int high) {
    while (true) {
        std::string in = readLine(prompt);

        bool valid = !in.empty() && in.size() <= 5;

        for (char c : in) {
            if (!isdigit(c)) valid = false;
        }

        if (valid) {
            int value = std::stoi(in);
            if (value >= low && value <= high) return value;
        }

        std::cout << "Please enter a number from " << low
                  << " to " << high << ".\n";
    }
}

void printMonitorList(const std::vector<Monitor>& monitors) {
    for (int i = 0; i < (int)monitors.size(); i++) {
        std::cout << i + 1 << ". " << monitors[i].getName()
                  << " - " << monitors[i].getUrl()
                  << " (every " << monitors[i].getIntervalSeconds() << "s)";
        if (!monitors[i].isActive()) std::cout << " [paused]";
        std::cout << "\n";
    }
}

int readMonitorNumber(int count) {
    while (true) {
        std::string in = readLine("Monitor number (0 to cancel): ");

        bool valid = !in.empty() && in.size() <= 4;
        for (char c : in) {
            if (!isdigit(c)) valid = false;
        }

        if (valid) {
            int n = std::stoi(in);
            if (n >= 0 && n <= count) return n;
        }
        std::cout << "Please enter a number from 0 to " << count << ".\n";
    }
}

CheckType readCheckType() {
    while (true) {
        std::string in = readLine("Check type (1 = http, 2 = tcp, 3 = dns): ");
        if (in == "1") return HTTP;
        if (in == "2") return TCP;
        if (in == "3") return DNS;
        std::cout << "Please enter 1, 2 or 3.\n";
    }
}

void addMonitor(std::vector<Monitor>& monitors) {
    std::string name;
    while (name.empty()) {
        name = readLine("Name: ");
    }

    std::string url = readUrl();
    if (url.empty()) return;

    int interval = readPositiveInt("Check interval (seconds): ", 75, 86400);
    CheckType type = readCheckType();
    int timeout = readPositiveInt("Timeout (seconds): ", 1, 30);

    if (!confirm("Add this monitor?")) return;

    monitorsMutex.lock();
    Monitor m(name, url, interval);
    m.setCheckType(type);
    m.setTimeoutSeconds(timeout);
    monitors.push_back(m);
    saveData(monitors);
    monitorsMutex.unlock();
    std::cout << "Monitor added.\n";

    if (!isSchedulerStarted()) {
        startScheduler(monitors);
        std::cout << "Monitoring started.\n";
    }
}

void editMonitor(std::vector<Monitor>& monitors) {
    if (monitors.empty()) {
        std::cout << "No monitors yet.\n";
        return;
    }

    printMonitorList(monitors);
    int n = readMonitorNumber((int)monitors.size());
    if (n == 0) return;
    Monitor& m = monitors[n - 1];

    std::cout << "\n1. Rename\n2. Change URL\n3. Change interval\n"
              << "4. Pause / resume\n5. Delete\n6. Change check type\n7. Change timeout\n0. Back\n";
    std::string choice = readLine("> ");

    monitorsMutex.lock();

    if (choice == "1") {
        std::string name = readLine("New name: ");
        if (!name.empty()) m.setName(name);
    } else if (choice == "2") {
        std::string url = readUrl();
        if (!url.empty()) m.setUrl(url);
    } else if (choice == "3") {
        m.setIntervalSeconds(readPositiveInt("New interval (seconds): ", 75, 86400));
    } else if (choice == "4") {
        m.setActive(!m.isActive());
        if (m.isActive()) std::cout << "Resumed.\n";
        else std::cout << "Paused.\n";
    } else if (choice == "5") {
        if (confirm("Delete " + m.getName() + "?")) {
            monitors.erase(monitors.begin() + (n - 1));
            std::cout << "Deleted.\n";
        }
    } else if (choice == "6") {
        m.setCheckType(readCheckType());
    } else if (choice == "7") {
        m.setTimeoutSeconds(readPositiveInt("New timeout (seconds): ", 1, 30));
    }

    saveData(monitors);
    monitorsMutex.unlock();
}

void showDashboard(std::vector<Monitor>& monitors) {
    if (monitors.empty()) {
        std::cout << "No monitors yet.\n";
        return;
    }

    monitorsMutex.lock();
    for (int i = 0; i < (int)monitors.size(); i++) {
        std::cout << i + 1 << ". " << monitors[i].getName()
                  << " - " << statusToString(monitors[i].getStatus());

        if (monitors[i].getLastCheckedAt() == 0) {
            std::cout << " (not checked yet)";
        } else {
            std::cout << " (checked " << time(nullptr) - monitors[i].getLastCheckedAt() << "s ago)";
        }

        if (!monitors[i].isActive()) std::cout << " [paused]";
        std::cout << "\n";
    }
    monitorsMutex.unlock();
}

void showReport(std::vector<Monitor>& monitors) {
    if (monitors.empty()) {
        std::cout << "No monitors yet.\n";
        return;
    }

    printMonitorList(monitors);
    int n = readMonitorNumber((int)monitors.size());
    if (n == 0) return;

    monitorsMutex.lock();
    printReport(monitors[n - 1].getName());
    monitorsMutex.unlock();
}



void manageAlertRules(std::vector<Monitor>& monitors) {
    if (monitors.empty()) {
        std::cout << "No monitors yet.\n";
        return;
    }

    printMonitorList(monitors);
    int n = readMonitorNumber((int)monitors.size());
    if (n == 0) return;
    Monitor& m = monitors[n - 1];

    std::cout << "Alert rule for " << m.getName() << ": slower than "
              << m.getLatencyThresholdMs() << " ms, or "
              << m.getFailuresBeforeAlert() << " failed checks in a row\n";

    if (confirm("Change the latency threshold?")) {
        int ms = readPositiveInt("New latency threshold (ms): ", 50, 10000);
        monitorsMutex.lock();
        m.setLatencyThresholdMs(ms);
        saveData(monitors);
        monitorsMutex.unlock();
        std::cout << "Saved.\n";
    }

    if (confirm("Change the failures rule?")) {
        int count = readPositiveInt("Failed checks in a row before alerting: ", 1, 20);
        monitorsMutex.lock();
        m.setFailuresBeforeAlert(count);
        saveData(monitors);
        monitorsMutex.unlock();
        std::cout << "Saved.\n";
    }
}


User* login(const std::vector<std::unique_ptr<User>>& users) {
    for (int attempt = 1; attempt <= 3; attempt++) {
        std::string name = readLine("Username: ");
        std::string pass = readLine("Password: ");

        for (const auto& u : users) {
            if (u->getUsername() == name && u->checkPassword(pass)) {
                return u.get();
            }
        }
        std::cout << "Wrong username or password. "
                  << 3 - attempt << " tries left.\n";
    }
    return nullptr;
}



int main() {
    auto users = loadUsers();
    User* user = login(users);
    if (user == nullptr) {
        std::cout << "Too many failed attempts.\n";
        return 0;
    }
    std::cout << "Logged in as " << user->getUsername()
            << " (" << user->getRole() << ")\n";

    std::vector<Monitor> monitors;
    loadData(monitors);
    if (!monitors.empty()) {
        std::cout << "Loaded " << monitors.size() << " monitor(s).\n";
        startScheduler(monitors);
    }

    while (true) {
        std::cout << "\n=== PingBoard ===\n"
                  << "1. View status dashboard\n";
        if (user->canModify()) {
            std::cout << "2. Add monitor\n"
                      << "3. Edit / remove monitor\n"
                      << "4. Manage alert rules\n";
        }
        std::cout << "5. View monitor report\n";
        if (user->canModify()) {
            std::cout << "6. Pause / resume monitoring\n";
        }
        std::cout << "7. Save & exit\n";

        int choice = readChoice();
        bool adminOnly = (choice == 2 || choice == 3 || choice == 4 || choice == 6);
        if (adminOnly && !user->canModify()) {
            std::cout << "Admin only.\n";
            continue;
        }
        switch (choice) {
            case 1: showDashboard(monitors); break;
            case 2: addMonitor(monitors); break;
            case 3: editMonitor(monitors); break;
            case 4: manageAlertRules(monitors); break;
            case 5: showReport(monitors); break;
            case 6:
                togglePause();
                if (isPaused()) std::cout << "Monitoring paused.\n";
                else std::cout << "Monitoring resumed.\n";
                break;
            case 7:
                if (confirm("Save and exit?")) {
                    monitorsMutex.lock();
                    saveData(monitors);
                    std::cout << "Goodbye!\n";
                    return 0;
                }
                break;
        }
    }
}
