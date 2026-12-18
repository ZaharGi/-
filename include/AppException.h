#pragma once
#include <stdexcept>
#include <string>

using namespace std;

class AppException : public runtime_error {
public:
    explicit AppException(const string& message) : runtime_error(message) {}
};
