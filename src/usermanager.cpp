#include "usermanager.h"

#include <fstream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

const std::string USERS_FILE = "data/users.json";
const std::string ADMIN_CODE = "pingboard-admin";

static void createDefaultUsers() {
    json data;
    data["users"] = json::array();
    data["users"].push_back({{"username", "admin"},
                             {"password", "admin123"},
                             {"role", "admin"}});
    data["users"].push_back({{"username", "viewer"},
                             {"password", "viewer123"},
                             {"role", "viewer"}});

    std::ofstream file(USERS_FILE);
    file << data.dump(2);
}

void UserManager::load() {
    std::ifstream file(USERS_FILE);
    if (!file.is_open()) {
        createDefaultUsers();
        file.open(USERS_FILE);
    }

    json data;
    try {
        file >> data;
    } catch (...) {
        return;
    }
    if (!data.contains("users")) return;

    for (int i = 0; i < (int)data["users"].size(); i++) {
        json item = data["users"][i];
        std::string username = item["username"];
        std::string password = item["password"];
        std::string role = item["role"];

        if (role == "admin") {
            users.push_back(std::make_unique<Admin>(username, password));
        } else {
            users.push_back(std::make_unique<Viewer>(username, password));
        }
    }
}

// returns the matching user, or nullptr if the login fails
User* UserManager::authenticate(const std::string& username, const std::string& password) {
    for (const auto& u : users) {
        if (u->getUsername() == username && u->checkPassword(password)) {
            return u.get();
        }
    }
    return nullptr;
}

bool UserManager::isAdminCode(const std::string& code) const {
    return code == ADMIN_CODE;
}

// creates an admin or viewer account; returns false if the username is empty or taken
bool UserManager::signUp(const std::string& username, const std::string& password, bool admin) {
    if (username.empty() || password.empty()) return false;
    for (const auto& u : users) {
        if (u->getUsername() == username) return false;
    }

    json data;
    std::ifstream in(USERS_FILE);
    in >> data;
    in.close();
    data["users"].push_back({{"username", username},
                             {"password", password},
                             {"role", admin ? "admin" : "viewer"}});
    std::ofstream out(USERS_FILE);
    out << data.dump(2);

    if (admin) {
        users.push_back(std::make_unique<Admin>(username, password));
    } else {
        users.push_back(std::make_unique<Viewer>(username, password));
    }
    return true;
}
