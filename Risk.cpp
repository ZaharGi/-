#include "Risk.h"
#include "Utils.h"
#include "AppException.h"

using namespace std;

string categoryName(int category) {
    switch (category) {
        case CAT_LOW:      return "Низкий";
        case CAT_MEDIUM:   return "Средний";
        case CAT_HIGH:     return "Высокий";
        case CAT_CRITICAL: return "Критичный";
        default:           return "Неизвестно";
    }
}

string categoryWord(int category) {
    switch (category) {
        case CAT_LOW:      return "низкий";
        case CAT_MEDIUM:   return "средний";
        case CAT_HIGH:     return "высокий";
        case CAT_CRITICAL: return "критичный";
        default:           return "неизвестно";
    }
}

static void checkText(const string& value, int maxChars, const string& fieldName) {  // Проверяет длину текста
    if (value.empty()) {
        throw AppException(fieldName + ": строка не должна быть пустой.");
    }
    if (utf8Length(value) > maxChars) {
        throw AppException(fieldName + ": не больше " + to_string(maxChars) + " символов.");
    }
}

Risk::Risk()
    : Entity(0), asset(""), threat(""), vulnerability(""),
      probability(1), damage(1), level(1), category(CAT_LOW) {}

Risk::Risk(int id, const string& asset, const string& threat,
           const string& vulnerability, int probability, int damage)
    : Entity(id), probability(1), damage(1), level(1), category(CAT_LOW) {
    setAsset(asset);
    setThreat(threat);
    setVulnerability(vulnerability);
    setScores(probability, damage);
}

void Risk::setAsset(const string& value) {
    checkText(value, ASSET_MAX_CHARS, "Актив");
    asset = value;
}

void Risk::setThreat(const string& value) {
    checkText(value, THREAT_MAX_CHARS, "Угроза");
    threat = value;
}

void Risk::setVulnerability(const string& value) {
    checkText(value, VULN_MAX_CHARS, "Уязвимость");
    vulnerability = value;
}

int Risk::categoryOf(int level) {
    if (level <= 4) return CAT_LOW;
    if (level <= 9) return CAT_MEDIUM;
    if (level <= 15) return CAT_HIGH;
    return CAT_CRITICAL;
}

void Risk::setScores(int newProbability, int newDamage) {
    if (newProbability < 1 || newProbability > 5) {
        throw AppException("Вероятность должна быть от 1 до 5.");
    }
    if (newDamage < 1 || newDamage > 5) {
        throw AppException("Ущерб должен быть от 1 до 5.");
    }
    probability = newProbability;
    damage = newDamage;
    level = probability * damage;
    category = categoryOf(level);
}

void Risk::printHeader() {
    cout << padRight("№", 4) << padRight("Актив", 15) << padRight("Угроза", 15)
         << padRight("Уязвимость", 15) << padRight("P", 3) << padRight("U", 3)
         << padRight("R", 4) << "Категория\n";
}

void Risk::print() const {
    cout << padRight(to_string(id), 4)
         << padRight(shortText(asset, 14), 15)
         << padRight(shortText(threat, 14), 15)
         << padRight(shortText(vulnerability, 14), 15)
         << padRight(to_string(probability), 3)
         << padRight(to_string(damage), 3)
         << padRight(to_string(level), 4)
         << categoryName(category) << "\n";
}

void Risk::printCard() const {
    cout << "Запись №" << id << "\n"
         << "  " << padRight("Актив:", 14) << asset << "\n"
         << "  " << padRight("Угроза:", 14) << threat << "\n"
         << "  " << padRight("Уязвимость:", 14) << vulnerability << "\n"
         << "  " << padRight("Вероятность:", 14) << probability << "\n"
         << "  " << padRight("Ущерб:", 14) << damage << "\n"
         << "  " << padRight("Величина:", 14) << level << " (" << categoryWord(category) << ")\n";
}

void Risk::save(ostream& out) const {  // Пишем поля отдельно, без служебных данных объекта
    writeInt(out, id);
    writeString(out, asset, RISK_ASSET_BYTES);
    writeString(out, threat, RISK_THREAT_BYTES);
    writeString(out, vulnerability, RISK_VULN_BYTES);
    writeInt(out, probability);
    writeInt(out, damage);
    writeInt(out, level);
    writeInt(out, category);
}

bool Risk::load(istream& in) {
    int newId = 0, newP = 0, newD = 0, newLevel = 0, newCategory = 0;
    readInt(in, newId);
    string newAsset = readString(in, RISK_ASSET_BYTES);
    string newThreat = readString(in, RISK_THREAT_BYTES);
    string newVuln = readString(in, RISK_VULN_BYTES);
    readInt(in, newP);
    readInt(in, newD);
    readInt(in, newLevel);
    readInt(in, newCategory);
    if (!in) {
        return false;       // дошли до конца файла
    }
    id = newId;
    asset = newAsset;
    threat = newThreat;
    vulnerability = newVuln;
    probability = newP;
    damage = newD;
    level = newLevel;
    category = newCategory;
    return true;
}
