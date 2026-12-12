#pragma once

#include <memory>
#include <string>
#include <vector>
#include "user.h"

class UserManager {
public:
    void load();
    User* authenticate(const std::string& username, const std::string& password);
    bool isAdminCode(const std::string& code) const;
    bool signUp(const std::string& username, const std::string& password, bool admin);

private:
    std::vector<std::unique_ptr<User>> users;
};
