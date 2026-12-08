#include "user.h"

#include <fstream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

const std::string USERS_FILE = "data/users.json";

User::User(std::string username, std::string password)
    : username(username), password(password) {}

std::string User::getUsername() const {
    return username;
}

bool User::checkPassword(const std::string& attempt) const {
    return attempt == password;
}

Admin::Admin(std::string username, std::string password)
    : User(username, password) {}

std::string Admin::getRole() const {
    return "admin";
}

bool Admin::canModify() const {
    return true;
}

Viewer::Viewer(std::string username, std::string password)
    : User(username, password) {}

std::string Viewer::getRole() const {
    return "viewer";
}

bool Viewer::canModify() const {
    return false;
}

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

std::vector<std::unique_ptr<User>> loadUsers() {
    std::vector<std::unique_ptr<User>> users;

    std::ifstream file(USERS_FILE);
    if (!file.is_open()) {
        createDefaultUsers();
        file.open(USERS_FILE);
    }

    json data;
    try {
        file >> data;
    } catch (...) {
        return users;
    }
    if (!data.contains("users")) return users;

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
    return users;
}