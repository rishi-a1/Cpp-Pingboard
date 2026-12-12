#include "user.h"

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
