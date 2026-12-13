#pragma once
#include <cstdint>
#include <string>

class Auth {  // Вход в программу. В файле хранятся логин, случайная соль и хэш пароля, сам пароль не хранится нигде.
private:
    std::string fileName;

public:
    Auth(const std::string& fileName = "users.dat") : fileName(fileName) {}

    static uint64_t hashPassword(uint64_t salt, const std::string& password);
    static uint64_t makeSalt();

    bool hasUsers() const;
    void addUser(const std::string& login, const std::string& password);
    bool check(const std::string& login, const std::string& password) const;
};
