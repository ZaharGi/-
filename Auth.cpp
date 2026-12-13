#include "Auth.h"
#include <chrono>
#include <cstdint>
#include <fstream>
#include <random>
#include "Utils.h"
#include "AppException.h"
using namespace std;

const size_t LOGIN_BYTES = 64;

uint64_t Auth::hashPassword(uint64_t salt, const string& password) {
    uint64_t hash = UINT64_C(14695981039346656037);
    const uint64_t prime = UINT64_C(1099511628211);

    for (int i = 0; i < 8; i++) {
        hash ^= (salt >> (i * 8)) & 0xFF;
        hash *= prime;
    }
    for (unsigned char c : password) {
        hash ^= c;
        hash *= prime;
    }
    return hash;
}

uint64_t Auth::makeSalt() {
    random_device device;
    uint64_t seed = device();
    seed = (seed << 32) ^ device();
    seed ^= static_cast<uint64_t>(
        chrono::steady_clock::now().time_since_epoch().count());
    mt19937_64 generator(seed);
    return generator();
}

bool Auth::hasUsers() const {
    ifstream in(fileName, ios::binary);
    if (!in) {
        return false;
    }
    in.peek();
    return !in.eof();
}

void Auth::addUser(const string& login, const string& password) {
    ofstream out(fileName, ios::binary | ios::app);
    if (!out) {
        throw AppException("Не удалось открыть файл " + fileName + " для записи.");
    }
    uint64_t salt = makeSalt();
    uint64_t hash = hashPassword(salt, password);
    writeString(out, login, LOGIN_BYTES);
    out.write(reinterpret_cast<const char*>(&salt), sizeof(salt));
    out.write(reinterpret_cast<const char*>(&hash), sizeof(hash));
    out.flush();
    if (!out) {
        throw AppException("Ошибка записи в файл " + fileName + ".");
    }
}

bool Auth::check(const string& login, const string& password) const {
    ifstream in(fileName, ios::binary);
    if (!in) {
        return false;
    }
    while (true) {
        string savedLogin = readString(in, LOGIN_BYTES);
        uint64_t salt = 0, hash = 0;
        in.read(reinterpret_cast<char*>(&salt), sizeof(salt));
        in.read(reinterpret_cast<char*>(&hash), sizeof(hash));
        if (!in) {
            return false;
        }
        if (savedLogin == login && hash == hashPassword(salt, password)) {
            return true;
        }
    }
}
