#include "Auth.h"
#include "AppException.h"

#include <QCryptographicHash>
#include <QFile>
#include <QLockFile>
#include <QRandomGenerator>
#include <QSaveFile>
#include <cstdint>
#include <cstring>

using namespace std;

const int loginBytes = 64;
const int saltBytes = 16;
const int hashBytes = 32;
// Новая запись: метка SHA-256, логин, соль, хеш. Старая начинается сразу с логина.
const QByteArray shaTag("\xffSHA256", 7);
const int oldRecordBytes = loginBytes + 2 * sizeof(uint64_t);
const int newRecordBytes = shaTag.size() + loginBytes + saltBytes + hashBytes;

static QByteArray hashPassword(const QByteArray& salt, const string& password) {
    QByteArray bytes = salt;
    bytes.append(QByteArray::fromStdString(password));
    return QCryptographicHash::hash(bytes, QCryptographicHash::Sha256);
}

static QByteArray makeRecord(const string& login, const string& password) {
    if (login.empty() || login.size() >= loginBytes || login.find('\0') != string::npos) {
        throw AppException("Некорректный логин.");
    }

    QByteArray salt(saltBytes, '\0');
    for (int i = 0; i < saltBytes; i++) {
        salt[i] = static_cast<char>(QRandomGenerator::system()->bounded(256));
    }

    QByteArray record = shaTag;
    record.append(QByteArray::fromStdString(login).leftJustified(loginBytes, '\0'));
    record.append(salt);
    record.append(hashPassword(salt, password));
    return record;
}

// Нужна только для первого входа владельца старой 80-байтовой записи.
static bool matchesOldPassword(const char* fields, const string& password) {
    uint64_t salt, savedHash;
    memcpy(&salt, fields, sizeof(salt));
    memcpy(&savedHash, fields + sizeof(salt), sizeof(savedHash));
    uint64_t hash = UINT64_C(14695981039346656037);
    const uint64_t prime = UINT64_C(1099511628211);
    for (int i = 0; i < 8; ++i) {
        hash ^= (salt >> (8 * i)) & 0xff;
        hash *= prime;
    }
    for (unsigned char byte : password) {
        hash ^= byte;
        hash *= prime;
    }
    return hash == savedHash;
}

static QByteArray readUsers(const QString& path) {
    QFile file(path);
    if (!file.exists()) return {};
    if (!file.open(QIODevice::ReadOnly)) throw AppException("Не удалось открыть файл пользователей.");
    const QByteArray data = file.readAll();
    if (file.error() != QFileDevice::NoError) throw AppException("Ошибка чтения файла пользователей.");
    return data;
}

static void saveUsers(const QString& path, const QByteArray& data) {
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit()) {
        throw AppException("Не удалось сохранить файл пользователей.");
    }
}

static void lockUsers(QLockFile& lock) {
    if (!lock.tryLock(3000)) throw AppException("Не удалось заблокировать файл пользователей.");
}

bool Auth::hasUsers() const {
    return QFile(QString::fromStdString(fileName)).size() > 0;
}

void Auth::addUser(const string& login, const string& password) {
    const QString path = QString::fromStdString(fileName);
    QLockFile lock(path + ".lock");
    lockUsers(lock);
    QByteArray users = readUsers(path);
    users.append(makeRecord(login, password));
    saveUsers(path, users);
}

bool Auth::check(const string& login, const string& password) const {
    const QString path = QString::fromStdString(fileName);
    QLockFile lock(path + ".lock");
    lockUsers(lock);
    QByteArray users = readUsers(path);

    qsizetype pos = 0;
    while (pos < users.size()) {
        const qsizetype start = pos;
        const bool oldFormat = users.mid(pos, shaTag.size()) != shaTag;
        int size = oldFormat ? oldRecordBytes : newRecordBytes;
        QByteArray record = users.mid(pos, size);
        if (record.size() != size) {
            throw AppException("Неполная запись пользователя.");
        }
        pos += size;

        if (!oldFormat) {
            record.remove(0, shaTag.size());
        }
        const QByteArray savedLogin = record.left(loginBytes);
        if (login != savedLogin.constData()) {
            continue;
        }

        if (oldFormat) {
            if (matchesOldPassword(record.constData() + loginBytes, password)) {
                users.replace(start, size, makeRecord(login, password));
                saveUsers(path, users);
                return true;
            }
        } else {
            const QByteArray salt = record.mid(loginBytes, saltBytes);
            const QByteArray savedHash = record.right(hashBytes);
            if (hashPassword(salt, password) == savedHash) {
                return true;
            }
        }
    }
    return false;
}
