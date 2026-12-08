#pragma once

#include <string>
#include <memory>
#include <vector>

class User {
public:
    User(std::string username, std::string password);
    virtual ~User() = default;

    std::string getUsername() const;
    bool checkPassword(const std::string& attempt) const;

    virtual std::string getRole() const = 0;
    virtual bool canModify() const = 0;

private:
    std::string username;
    std::string password;
};

class Admin : public User {
public:
    Admin(std::string username, std::string password);

    std::string getRole() const override;
    bool canModify() const override;
};

class Viewer : public User {
public:
    Viewer(std::string username, std::string password);

    std::string getRole() const override;
    bool canModify() const override;
};

std::vector<std::unique_ptr<User>> loadUsers();