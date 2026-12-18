#pragma once
#include <ios>
#include <string>
#include "Entity.h"
#include "Interfaces.h"

using namespace std;

enum RiskCategory {  // Категории риска
    CAT_LOW = 1,  // низкий
    CAT_MEDIUM = 2, // средний
    CAT_HIGH = 3,  // высокий
    CAT_CRITICAL = 4 // критичный
};

string categoryName(int category); // Низкий
string categoryWord(int category);

const int ASSET_MAX_CHARS = 50;  // Лимиты текстовых полей в символах
const int THREAT_MAX_CHARS = 100;
const int VULN_MAX_CHARS = 100;

const size_t RISK_ASSET_BYTES = 100;  // Размеры полей в файле в байтах
const size_t RISK_THREAT_BYTES = 200;
const size_t RISK_VULN_BYTES = 200;

const streamoff RISK_RECORD_BYTES =  // Пять чисел int и три строки
    static_cast<streamoff>(5 * sizeof(int) + RISK_ASSET_BYTES + RISK_THREAT_BYTES + RISK_VULN_BYTES);


class Risk : public Entity, public Printable, public FileStorable {  // Запись о риске
private:
    string asset;  // актив
    string threat;  // угроза
    string vulnerability; // уязвимость
    int probability;  // вероятность 1..5
    int damage;  // ущерб 1..5
    int level; // величина риска = вероятность * ущерб
    int category;  // категория по величине

public:
    Risk();
    Risk(int id, const string& asset, const string& threat,
         const string& vulnerability, int probability, int damage);

    const string& getAsset() const { return asset; }
    const string& getThreat() const { return threat; }
    const string& getVulnerability() const { return vulnerability; }
    int getProbability() const { return probability; }
    int getDamage() const { return damage; }
    int getLevel() const { return level; }
    int getCategory() const { return category; }

    void setAsset(const string& value);  // Сеттеры текста бросают исключение при ошибке
    void setThreat(const string& value);
    void setVulnerability(const string& value);
    void setScores(int newProbability, int newDamage);  // Пересчитывает величину и категорию

    static int categoryOf(int level);  // Категория по величине риска

    static void printHeader();
    void print() const override; // одна строка таблицы
    void printCard() const; // все поля записи
    void save(ostream& out) const override;
    bool load(istream& in) override;
};
