#include "app.h"

#include <cctype>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <string>
#include <vector>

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

void printMonitorList(MonitorManager& monitors) {
    for (int i = 0; i < monitors.size(); i++) {
        std::cout << i + 1 << ". " << monitors.get(i).getName()
                  << " - " << monitors.get(i).getUrl()
                  << " (every " << monitors.get(i).getIntervalSeconds() << "s)";
        if (!monitors.get(i).isActive()) std::cout << " [paused]";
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

App::App() : scheduler(monitors, store, alerts) {}

void App::addMonitor() {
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

    monitors.lock();
    Monitor m(name, url, interval);
    m.setCheckType(type);
    m.setTimeoutSeconds(timeout);
    monitors.add(m);
    monitors.unlock();
    store.save(monitors);
    std::cout << "Monitor added.\n";

    scheduler.start();
}

void App::editMonitor() {
    if (monitors.size() == 0) {
        std::cout << "No monitors yet.\n";
        return;
    }

    printMonitorList(monitors);
    int n = readMonitorNumber(monitors.size());
    if (n == 0) return;
    Monitor& m = monitors.get(n - 1);

    std::cout << "\n1. Rename\n2. Change URL\n3. Change interval\n"
              << "4. Pause / resume\n5. Delete\n6. Change check type\n7. Change timeout\n0. Back\n";
    std::string choice = readLine("> ");

    monitors.lock();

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
            monitors.remove(n - 1);
            std::cout << "Deleted.\n";
        }
    } else if (choice == "6") {
        m.setCheckType(readCheckType());
    } else if (choice == "7") {
        m.setTimeoutSeconds(readPositiveInt("New timeout (seconds): ", 1, 30));
    }

    store.save(monitors);
    monitors.unlock();
}

void App::showDashboard() {
    if (monitors.size() == 0) {
        std::cout << "No monitors yet.\n";
        return;
    }

    monitors.lock();
    for (int i = 0; i < monitors.size(); i++) {
        std::cout << i + 1 << ". " << monitors.get(i).getName()
                  << " - " << statusToString(monitors.get(i).getStatus());

        if (monitors.get(i).getLastCheckedAt() == 0) {
            std::cout << " (not checked yet)";
        } else {
            std::cout << " (checked " << time(nullptr) - monitors.get(i).getLastCheckedAt() << "s ago)";
        }

        if (!monitors.get(i).isActive()) std::cout << " [paused]";
        std::cout << "\n";
    }
    monitors.unlock();
}

void App::showReport() {
    if (monitors.size() == 0) {
        std::cout << "No monitors yet.\n";
        return;
    }

    printMonitorList(monitors);
    int n = readMonitorNumber(monitors.size());
    if (n == 0) return;

    monitors.lock();
    std::string name = monitors.get(n - 1).getName();
    std::vector<json> records = store.recordsFor(name);
    monitors.unlock();

    int total = 0;
    int upCount = 0;
    int sumLatency = 0;
    int maxLatency = 0;

    for (int i = 0; i < (int)records.size(); i++) {
        total++;
        std::string status = records[i]["status"];
        if (status == "up") upCount++;

        int latency = records[i]["latencyMs"];
        sumLatency += latency;
        if (latency > maxLatency) maxLatency = latency;
    }

    if (total == 0) {
        std::cout << "No checks recorded yet.\n";
        return;
    }

    std::cout << "Report for " << name << "\n"
              << "  Checks: " << total << "\n"
              << "  Uptime: " << upCount * 100 / total << "%\n"
              << "  Average latency: " << sumLatency / total << " ms\n"
              << "  Slowest: " << maxLatency << " ms\n";

    std::cout << "  Recent checks:\n";
    int shown = 0;
    for (int i = (int)records.size() - 1; i >= 0 && shown < 5; i--) {
        time_t when = (time_t)(long)records[i]["time"];
        char timeText[20];
        strftime(timeText, sizeof(timeText), "%H:%M:%S", localtime(&when));

        std::string status = records[i]["status"];
        int latency = records[i]["latencyMs"];
        std::string error = records[i].value("error", "");

        std::cout << "    " << timeText << "  " << status << "  " << latency << " ms";
        if (!error.empty()) std::cout << "  (" << error << ")";
        std::cout << "\n";
        shown++;
    }
}



void App::manageAlertRules() {
    if (monitors.size() == 0) {
        std::cout << "No monitors yet.\n";
        return;
    }

    printMonitorList(monitors);
    int n = readMonitorNumber(monitors.size());
    if (n == 0) return;
    Monitor& m = monitors.get(n - 1);

    std::cout << "Alert rule for " << m.getName() << ": slower than "
              << m.getLatencyThresholdMs() << " ms, or "
              << m.getFailuresBeforeAlert() << " failed checks in a row\n";

    if (confirm("Change the latency threshold?")) {
        int ms = readPositiveInt("New latency threshold (ms): ", 50, 10000);
        monitors.lock();
        m.setLatencyThresholdMs(ms);
        store.save(monitors);
        monitors.unlock();
        std::cout << "Saved.\n";
    }

    if (confirm("Change the failures rule?")) {
        int count = readPositiveInt("Failed checks in a row before alerting: ", 1, 20);
        monitors.lock();
        m.setFailuresBeforeAlert(count);
        store.save(monitors);
        monitors.unlock();
        std::cout << "Saved.\n";
    }
}


int App::run() {
    users.load();
    std::string start = readLine("1) Log in  2) Sign up as viewer  3) Sign up as admin: ");
    if (start == "2" || start == "3") {
        bool wantAdmin = (start == "3");
        bool allowed = true;
        if (wantAdmin) {
            allowed = false;
            for (int tries = 1; tries <= 2 && !allowed; tries++) {
                allowed = users.isAdminCode(readLine("Admin code: "));
                if (!allowed) {
                    std::cout << "Wrong admin code. " << 2 - tries << " tries left.\n";
                }
            }
        }
        if (allowed) {
            std::string name = readLine("New username: ");
            std::string pass = readLine("New password: ");
            if (users.signUp(name, pass, wantAdmin)) {
                std::cout << "Account created.\n";
                current = users.authenticate(name, pass);
            } else {
                std::cout << "Username taken or empty. Please log in.\n";
            }
        } else {
            std::cout << "Admin sign-up cancelled. Please log in.\n";
        }
    }
    for (int attempt = 1; attempt <= 3 && current == nullptr; attempt++) {
        std::string name = readLine("Username: ");
        std::string pass = readLine("Password: ");

        current = users.authenticate(name, pass);
        if (current == nullptr) {
            std::cout << "Wrong username or password. "
                      << 3 - attempt << " tries left.\n";
        }
    }
    if (current == nullptr) {
        std::cout << "Too many failed attempts.\n";
        return 0;
    }
    std::cout << "Logged in as " << current->getUsername()
            << " (" << current->getRole() << ")\n";

    store.load(monitors);
    if (monitors.size() > 0) {
        std::cout << "Loaded " << monitors.size() << " monitor(s).\n";
        scheduler.start();
    }

    while (true) {
        std::cout << "\n=== PingBoard ===\n"
                  << "1. View status dashboard\n";
        if (current->canModify()) {
            std::cout << "2. Add monitor\n"
                      << "3. Edit / remove monitor\n"
                      << "4. Manage alert rules\n";
        }
        std::cout << "5. View monitor report\n";
        if (current->canModify()) {
            std::cout << "6. Pause / resume monitoring\n";
        }
        std::cout << "7. Save & exit\n";

        int choice = readChoice();
        bool adminOnly = (choice == 2 || choice == 3 || choice == 4 || choice == 6);
        if (adminOnly && !current->canModify()) {
            std::cout << "Admin only.\n";
            continue;
        }
        switch (choice) {
            case 1: showDashboard(); break;
            case 2: addMonitor(); break;
            case 3: editMonitor(); break;
            case 4: manageAlertRules(); break;
            case 5: showReport(); break;
            case 6:
                scheduler.togglePause();
                if (scheduler.isPaused()) std::cout << "Monitoring paused.\n";
                else std::cout << "Monitoring resumed.\n";
                break;
            case 7:
                if (confirm("Save and exit?")) {
                    monitors.lock();
                    store.save(monitors);
                    std::cout << "Goodbye!\n";
                    return 0;
                }
                break;
        }
    }
}
