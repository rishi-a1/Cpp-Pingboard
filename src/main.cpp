#include <cstdlib>
#include <iostream>
#include <string>
#include <cctype>
#include <vector>
#include "monitor.h"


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

int readPositiveInt(const std::string& prompt) {
    while (true) {
        std::string in = readLine(prompt);

        bool valid = !in.empty() && in.size() <= 5;

        for (char c : in) {
            if (!isdigit(c)) valid = false;
        }

        if (valid) {
            int value = std::stoi(in);
            if (value >= 75 && value <= 86400) return value;
        }

        std::cout << "Please enter a number from 75 to 86400.\n";
    }
}

void addMonitor(std::vector<Monitor>& monitors) {
    std::string name;
    while (name.empty()) {
        name = readLine("Name: ");
    }

    std::string url = readUrl();
    if (url.empty()) return;

    int interval = readPositiveInt("Check interval (seconds): ");

    if (!confirm("Add this monitor?")) return;

    monitors.push_back(Monitor(name, url, interval));
    std::cout << "Monitor added.\n";

}

int main() {
    std::vector<Monitor> monitors;
    while (true) {
        std::cout << "\n=== PingBoard ===\n"
                  << "1. View status dashboard\n"
                  << "2. Add monitor\n"
                  << "3. Edit / remove monitor\n"
                  << "4. Manage alert rules\n"
                  << "5. View monitor report\n"
                  << "6. Start monitoring\n"
                  << "7. Save & exit\n";

        switch (readChoice()) {
            case 1: std::cout << "Dashboard: not implemented yet.\n"; break;
            case 2: addMonitor(monitors); break;
            case 3: std::cout << "Edit / remove: not implemented yet.\n"; break;
            case 4: std::cout << "Alert rules: not implemented yet.\n"; break;
            case 5: std::cout << "Report: not implemented yet.\n"; break;
            case 6:
                std::cout << "Monitoring started (press q + Enter to stop)\n";
                while (readLine("") != "q") {}
                std::cout << "Monitoring stopped.\n";
                break;
            case 7:
                if (confirm("Save and exit?")) {
                    std::cout << "Goodbye!\n";
                    return 0;
                }
                break;
        }
    }
}
