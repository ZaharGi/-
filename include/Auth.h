#pragma once
#include <string>

using namespace std;

class Auth {  // Вход в программу. В файле хранятся логин, случайная соль и хэш пароля, сам пароль не хранится нигде.
private:
    string fileName;

public:
    Auth(const string& fileName = "users.dat") : fileName(fileName) {}

    bool hasUsers() const;
    void addUser(const string& login, const string& password);
    bool check(const string& login, const string& password) const;
};
