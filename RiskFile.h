#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include "Risk.h"

struct Summary {  // Итог сводки по категориям
    int total = 0;                          // всего записей
    int counts[5] = {0, 0, 0, 0, 0};        // число записей по категориям (индексы 1..4)
    int maxLevel = 0;                       // наибольшая величина риска
    int maxId = 0;                          // номер записи с наибольшей величиной
};

struct RiskMeasure {
    std::string text;
    bool done = false;
};

struct IncidentLoss {
    int assetRubles = 0;
    int lossPercent = 0;
    int downtimeHourlyRubles = 0;
    int downtimeHours = 0;

    std::int64_t total() const {
        const std::int64_t assetLoss = (static_cast<std::int64_t>(assetRubles) * lossPercent + 50) / 100;
        const std::int64_t downtimeLoss = static_cast<std::int64_t>(downtimeHourlyRubles) * downtimeHours;
        return assetLoss + downtimeLoss;
    }
};

struct RiskDetails {
    RiskMeasure measure;
    IncidentLoss loss;
};

const int MEASURE_MAX_CHARS = 200;
std::string measureStatus(const RiskMeasure& measure);

class RiskFile {  // Добавляет, изменяет, удаляет и ищет записи прямо в бинарном файле
private:
    std::string fileName;
    std::string missingHint;    // подсказка, что делать, если файла нет

    std::streamoff sizeBytes() const;
    void checkFormat() const;   // размер файла должен делиться на размер записи
    std::string detailsName() const;
    void writeDetails(const std::map<int, RiskDetails>& details) const;
    void saveLoss(int id, IncidentLoss loss) const;
    void removeDetails(int id) const;

public:
    RiskFile(const std::string& fileName, const std::string& missingHint = "");

    const std::string& getName() const { return fileName; }
    std::string tempName() const { return fileName + ".tmp"; }

    bool exists() const;
    void requireExists() const;     // бросает исключение, если файла нет

    void clear();                   // создать пустой файл (или очистить существующий)
    int count() const;              // сколько записей в файле
    int nextId() const;             // наибольший номер плюс один

    int add(Risk r, IncidentLoss loss = {}); // присвоить номер, дописать в конец и вернуть номер
    void append(const Risk& r);     // дописать запись как есть
    bool read(int id, Risk& out) const;   // найти запись по номеру
    bool update(const Risk& r);     // записать на то же место (по номеру), false если нет такой
    bool update(const Risk& r, IncidentLoss loss);
    bool remove(int id);            // удалить через временный файл, false если нет такой
    void replaceWith(const std::string& tmpName);   // заменить файл временным
    void clearDetails() const;
    std::map<int, RiskDetails> readDetails() const;
    RiskDetails readDetails(int id) const;
    RiskMeasure readMeasure(int id) const;
    void saveMeasure(int id, const RiskMeasure& measure) const;
    int completeMeasure(int id, RiskMeasure measure, int probability, int damage);

    int printAll() const;                       // вывести записи, вернуть их число
    int search(const std::string& key) const;   // вывести записи, где в активе есть key
    int exportTo(const std::string& targetName, int threshold) const;  // отбор во второй файл
    Summary summarize() const;
    std::vector<Risk> readAll() const;          // для сортировки и фильтрации
};
