#include "RiskFile.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include "AppException.h"
#include "Utils.h"

using namespace std;

RiskFile::RiskFile(const string& fileName, const string& missingHint)
    : fileName(fileName), missingHint(missingHint) {}

bool RiskFile::exists() const {
    ifstream in(fileName, ios::binary);
    return static_cast<bool>(in);
}

void RiskFile::requireExists() const {
    if (!exists()) {
        string message = "Файл " + fileName + " не найден.";
        if (!missingHint.empty()) {
            message += " " + missingHint;
        }
        throw AppException(message);
    }
}

streamoff RiskFile::sizeBytes() const {
    ifstream in(fileName, ios::binary | ios::ate);   // ate - встать в конец файла
    if (!in) {
        throw AppException("Не удалось открыть файл " + fileName + " для чтения.");
    }
    return in.tellg();
}

void RiskFile::checkFormat() const {
    if (sizeBytes() % RISK_RECORD_BYTES != 0) {
        throw AppException("Ошибка чтения файла " + fileName +
                           ": файл повреждён или имеет неверный формат.");
    }
}

void RiskFile::clear() {
    clearDetails();
    ofstream out(fileName, ios::binary | ios::trunc);
    if (!out) {
        throw AppException("Не удалось открыть файл " + fileName + " для записи.");
    }
}

int RiskFile::count() const {
    requireExists();
    checkFormat();
    return static_cast<int>(sizeBytes() / RISK_RECORD_BYTES);
}

int RiskFile::nextId() const {
    if (!exists()) {
        return 1;
    }
    checkFormat();
    ifstream in(fileName, ios::binary);
    int maxId = 0;
    Risk r;
    while (r.load(in)) {
        if (r.getId() > maxId) {
            maxId = r.getId();
        }
    }
    return maxId + 1;
}


void RiskFile::append(const Risk& r) {
    ofstream out(fileName, ios::binary | ios::app);
    if (!out) {
        throw AppException("Не удалось открыть файл " + fileName + " для записи.");
    }
    r.save(out);
    out.flush();
    if (!out) {
        throw AppException("Ошибка записи в файл " + fileName + ".");
    }
}

int RiskFile::add(Risk r, IncidentLoss loss) {
    r.setId(nextId());
    removeDetails(r.getId());  // После удаления последней записи её номер может использоваться снова.
    if (loss.assetRubles != 0 || loss.lossPercent != 0 ||
        loss.downtimeHourlyRubles != 0 || loss.downtimeHours != 0) {
        saveLoss(r.getId(), loss);
    }
    append(r);
    return r.getId();
}

bool RiskFile::read(int id, Risk& out) const {
    requireExists();
    checkFormat();
    ifstream in(fileName, ios::binary);
    Risk r;
    while (r.load(in)) {
        if (r.getId() == id) {
            out = r;
            return true;
        }
    }
    return false;
}

bool RiskFile::update(const Risk& r) {  // Перезаписывает запись на месте благодаря фиксированному размеру
    requireExists();
    checkFormat();
    fstream io(fileName, ios::in | ios::out | ios::binary);
    if (!io) {
        throw AppException("Не удалось открыть файл " + fileName + " для записи.");
    }
    Risk current;
    while (true) {
        streampos position = io.tellg();     // запоминаем, где начинается запись
        if (!current.load(io)) {
            break;
        }
        if (current.getId() == r.getId()) {
            io.seekp(position);                   // возвращаемся и пишем поверх
            r.save(io);
            io.flush();
            if (!io) {
                throw AppException("Ошибка записи в файл " + fileName + ".");
            }
            return true;
        }
    }
    return false;
}

bool RiskFile::update(const Risk& r, IncidentLoss loss) {
    Risk previous;
    if (!read(r.getId(), previous) || !update(r)) {
        return false;
    }
    try {
        saveLoss(r.getId(), loss);
    } catch (const AppException&) {
        if (!update(previous)) {
            throw AppException("Не удалось вернуть прежние данные риска.");
        }
        throw;
    }
    return true;
}

bool RiskFile::remove(int id) {  // Заменяет исходный файл после записи оставшихся рисков во временный
    requireExists();
    checkFormat();
    bool found = false;
    {
        ifstream in(fileName, ios::binary);
        ofstream out(tempName(), ios::binary | ios::trunc);
        if (!in || !out) {
            throw AppException("Не удалось открыть файл " + tempName() + " для записи.");
        }
        Risk r;
        while (r.load(in)) {
            if (r.getId() == id) {
                found = true;
            } else {
                r.save(out);
            }
        }
        out.flush();
        if (!out) {
            throw AppException("Ошибка записи в файл " + tempName() + ".");
        }
    }   // здесь оба файла закрываются
    if (!found) {
        error_code error;
        filesystem::remove(tempName(), error);
        return false;
    }
    replaceWith(tempName());
    removeDetails(id);
    return true;
}

void RiskFile::replaceWith(const string& tmpName) {
    error_code ec;
    filesystem::rename(tmpName, fileName, ec);
    if (ec) {
        filesystem::remove(fileName, ec);  // на некоторых системах rename не заменяет существующий файл
        filesystem::rename(tmpName, fileName, ec);
        if (ec) {
            throw AppException("Не удалось заменить файл " + fileName + ".");
        }
    }
}


string measureStatus(const RiskMeasure& measure) {
    if (measure.text.empty()) {
        return "Нет меры";
    }
    return measure.done ? "Выполнена" : "Запланирована";
}

string RiskFile::detailsName() const {
    return fileName + ".measures";
}

static IncidentLoss readIncidentLoss(istream& row) {
    IncidentLoss loss;
    row >> ws;
    if (row.eof()) {
        return loss;
    }

    if (row.peek() == 'L') {
        string marker;
        if (!(row >> marker >> loss.assetRubles >> loss.lossPercent
                  >> loss.downtimeHourlyRubles >> loss.downtimeHours) || marker != "Loss") {
            throw AppException("Ошибка чтения суммы потерь.");
        }
        return loss;
    }

    int recovery = 0;  // У старых записей есть готовые суммы, но нет ставки и длительности простоя.
    int downtime = 0;
    if (!(row >> recovery)) {
        throw AppException("Ошибка чтения суммы потерь.");
    }
    row >> ws;
    if (!row.eof() && !(row >> downtime)) {
        throw AppException("Ошибка чтения суммы потерь.");
    }
    row >> ws;
    if (!row.eof()) {
        bool byAssetValue;
        if (!(row >> byAssetValue >> loss.assetRubles >> loss.lossPercent)) {
            throw AppException("Ошибка чтения суммы потерь.");
        }
        if (byAssetValue) {
            return loss;
        }
    }
    return {recovery, recovery > 0 ? 100 : 0, downtime, downtime > 0 ? 1 : 0};
}

map<int, RiskDetails> RiskFile::readDetails() const {
    map<int, RiskDetails> details;
    const string name = detailsName();
    error_code error;
    const bool exists = filesystem::exists(name, error);
    if (error) {
        throw AppException("Не удалось проверить файл дополнительных данных.");
    }
    if (!exists) {
        return details;
    }

    ifstream in(name, ios::binary);
    if (!in) {
        throw AppException("Не удалось открыть файл дополнительных данных.");
    }
    string line;
    while (getline(in, line)) {
        istringstream row(line);
        int id;
        RiskDetails entry;
        if (!(row >> id >> entry.measure.done >> quoted(entry.measure.text))) {
            throw AppException("Ошибка чтения дополнительных данных риска.");
        }
        entry.loss = readIncidentLoss(row);
        const IncidentLoss& loss = entry.loss;
        if (loss.assetRubles < 0 || loss.lossPercent < 0 || loss.lossPercent > 100 ||
            loss.downtimeHourlyRubles < 0 || loss.downtimeHours < 0) {
            throw AppException("Ошибка чтения суммы потерь.");
        }
        details[id] = entry;
    }
    if (!in.eof()) {
        throw AppException("Ошибка чтения дополнительных данных риска.");
    }
    return details;
}

RiskDetails RiskFile::readDetails(int id) const {
    const auto details = readDetails();
    const auto entry = details.find(id);
    return entry == details.end() ? RiskDetails{} : entry->second;
}

RiskMeasure RiskFile::readMeasure(int id) const {
    return readDetails(id).measure;
}

void RiskFile::saveLoss(int id, IncidentLoss loss) const {
    if (loss.assetRubles < 0 || loss.downtimeHourlyRubles < 0 || loss.downtimeHours < 0) {
        throw AppException("Стоимость, ставка и часы простоя не могут быть отрицательными.");
    }
    if (loss.lossPercent < 0 || loss.lossPercent > 100) {
        throw AppException("Доля потерь должна быть от 0 до 100%.");
    }
    auto details = readDetails();
    IncidentLoss& previous = details[id].loss;
    if (previous.assetRubles != loss.assetRubles || previous.lossPercent != loss.lossPercent ||
        previous.downtimeHourlyRubles != loss.downtimeHourlyRubles || previous.downtimeHours != loss.downtimeHours) {
        previous = loss;
        writeDetails(details);
    }
}

void RiskFile::saveMeasure(int id, const RiskMeasure& measure) const {
    Risk risk;
    if (!read(id, risk)) {
        throw AppException("Риск с таким номером не найден.");
    }
    const string text = trim(measure.text);
    if (text.empty() || utf8Length(text) > MEASURE_MAX_CHARS || text.find_first_of("\r\n") != string::npos) {
        throw AppException("Введите текст меры в одну строку (от 1 до 200 символов).");
    }
    auto details = readDetails();
    details[id].measure = {text, measure.done};
    writeDetails(details);
}

int RiskFile::completeMeasure(int id, RiskMeasure measure, int probability, int damage) {
    Risk previous;
    if (!read(id, previous)) {
        throw AppException("Риск с таким номером не найден.");
    }

    Risk updated = previous;
    updated.setScores(probability, damage);
    if (!update(updated)) {
        throw AppException("Риск с таким номером не найден.");
    }

    measure.done = true;
    try {
        saveMeasure(id, measure);
    } catch (const AppException&) {
        if (!update(previous)) {  // Если статус не сохранился, возвращаем прежние оценки.
            throw AppException("Не удалось вернуть прежние оценки риска.");
        }
        throw;
    }
    return updated.getLevel();
}

void RiskFile::writeDetails(const map<int, RiskDetails>& details) const {
    const string tmp = detailsName() + ".tmp";
    ofstream out(tmp, ios::binary);
    for (const auto& entry : details) {
        const RiskDetails& data = entry.second;
        out << entry.first << ' ' << data.measure.done << ' ' << quoted(data.measure.text)
            << " Loss " << data.loss.assetRubles << ' ' << data.loss.lossPercent
            << ' ' << data.loss.downtimeHourlyRubles << ' ' << data.loss.downtimeHours << '\n';
    }
    out.close();
    if (!out) {
        throw AppException("Не удалось записать файл дополнительных данных.");
    }
    error_code error;
    filesystem::rename(tmp, detailsName(), error);
    if (error) {
        throw AppException("Не удалось заменить файл дополнительных данных.");
    }
}

void RiskFile::removeDetails(int id) const {
    auto details = readDetails();
    if (details.erase(id) != 0) {
        writeDetails(details);
    }
}

void RiskFile::clearDetails() const {
    error_code error;
    filesystem::remove(detailsName(), error);
    if (error) {
        throw AppException("Не удалось очистить файл дополнительных данных.");
    }
}


int RiskFile::printAll() const {
    requireExists();
    checkFormat();
    ifstream in(fileName, ios::binary);
    Risk r;
    int n = 0;
    while (r.load(in)) {
        if (n == 0) {
            Risk::printHeader();
        }
        r.print();
        n++;
    }
    return n;
}

int RiskFile::search(const string& key) const {  // Ключ - часть названия актива, регистр учитывается
    requireExists();
    checkFormat();
    ifstream in(fileName, ios::binary);
    Risk r;
    int n = 0;
    while (r.load(in)) {
        if (r.getAsset().find(key) != string::npos) {
            if (n == 0) {
                Risk::printHeader();
            }
            r.print();
            n++;
        }
    }
    return n;
}

int RiskFile::exportTo(const string& targetName, int threshold) const {
    requireExists();
    checkFormat();
    ifstream in(fileName, ios::binary);
    ofstream out(targetName, ios::binary | ios::trunc);
    if (!out) {
        throw AppException("Не удалось открыть файл " + targetName + " для записи.");
    }
    Risk r;
    int n = 0;
    while (r.load(in)) {
        if (r.getLevel() >= threshold) {
            r.save(out);
            n++;
        }
    }
    out.flush();
    if (!out) {
        throw AppException("Ошибка записи в файл " + targetName + ".");
    }
    return n;
}

Summary RiskFile::summarize() const {
    requireExists();
    checkFormat();
    ifstream in(fileName, ios::binary);
    Summary s;
    Risk r;
    while (r.load(in)) {
        s.total++;
        if (r.getCategory() >= 1 && r.getCategory() <= 4) {
            s.counts[r.getCategory()]++;
        }
        if (r.getLevel() > s.maxLevel) {
            s.maxLevel = r.getLevel();
            s.maxId = r.getId();
        }
    }
    return s;
}

vector<Risk> RiskFile::readAll() const {
    requireExists();
    checkFormat();
    ifstream in(fileName, ios::binary);
    vector<Risk> list;
    Risk r;
    while (r.load(in)) {
        list.push_back(r);
    }
    return list;
}
