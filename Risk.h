#pragma once
#include <ios>
#include <string>
#include "Entity.h"
#include "Interfaces.h"

enum RiskCategory {  // Категории риска
    CAT_LOW = 1,  // низкий
    CAT_MEDIUM = 2, // средний
    CAT_HIGH = 3,  // высокий
    CAT_CRITICAL = 4 // критичный
};

std::string categoryName(int category); // Низкий
std::string categoryWord(int category);

const int ASSET_MAX_CHARS = 50;  // Лимиты текстовых полей в символах
const int THREAT_MAX_CHARS = 100;
const int VULN_MAX_CHARS = 100;

const size_t RISK_ASSET_BYTES = 100;  // Размеры полей в файле в байтах
const size_t RISK_THREAT_BYTES = 200;
const size_t RISK_VULN_BYTES = 200;

const std::streamoff RISK_RECORD_BYTES =  // Пять чисел int и три строки
    static_cast<std::streamoff>(5 * sizeof(int) + RISK_ASSET_BYTES + RISK_THREAT_BYTES + RISK_VULN_BYTES);


class Risk : public Entity, public Printable, public FileStorable {  // Запись о риске
private:
    std::string asset;  // актив
    std::string threat;  // угроза
    std::string vulnerability; // уязвимость
    int probability;  // вероятность 1..5
    int damage;  // ущерб 1..5
    int level; // величина риска = вероятность * ущерб
    int category;  // категория по величине

public:
    Risk();
    Risk(int id, const std::string& asset, const std::string& threat,
         const std::string& vulnerability, int probability, int damage);

    const std::string& getAsset() const { return asset; }
    const std::string& getThreat() const { return threat; }
    const std::string& getVulnerability() const { return vulnerability; }
    int getProbability() const { return probability; }
    int getDamage() const { return damage; }
    int getLevel() const { return level; }
    int getCategory() const { return category; }

    void setAsset(const std::string& value);  // Сеттеры текста бросают исключение при ошибке
    void setThreat(const std::string& value);
    void setVulnerability(const std::string& value);
    void setScores(int newProbability, int newDamage);  // Пересчитывает величину и категорию

    static int categoryOf(int level);  // Категория по величине риска

    static void printHeader();
    void print() const override; // одна строка таблицы
    void printCard() const; // все поля записи
    void save(std::ostream& out) const override;
    bool load(std::istream& in) override;
};
