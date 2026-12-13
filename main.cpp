#include <cstdio>
#include <iostream>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif
#include "Auth.h"
#include "RiskFile.h"
#include "Sorting.h"
#include "Utils.h"
#include "AppException.h"
using namespace std;


void printBanner() {
    cout << "Реестор рисков информационной безопастности\n";
}

void printCancel() {
    cout << "Операция отменена. Файл не изменён.\n";
}

void printMenu() {
    cout << "\n      Главное меню   \n"
         << " 1. Создать файл и ввести записи\n"
         << " 2. Просмотреть записи\n"
         << " 3. Добавить запись\n"
         << " 4. Изменить запись\n"
         << " 5. Удалить запись\n"
         << " 6. Найти по названию актива\n"
         << " 7. Сортировка\n"
         << " 8. Фильтрация\n"
         << " 9. Сформировать файл отчёта\n"
         << "10. Просмотреть файл отчёта\n"
         << "11. Сводка по категориям\n"
         << "12. Мера по снижению риска\n"
         << " 0. Выход\n";
}


bool inputRisk(Risk& result) {  // Спрашивает все поля нового риска. Возвращает false, если пользователь отменил ввод.
    string asset, threat, vulnerability;
    int probability = 0, damage = 0;
    if (!askText("Актив", "Наименование актива (до 50 символов): ", ASSET_MAX_CHARS, asset)) return false;
    if (!askText("Угроза", "Угроза (до 100 символов): ", THREAT_MAX_CHARS, threat)) return false;
    if (!askText("Уязвимость", "Уязвимость (до 100 символов): ", VULN_MAX_CHARS, vulnerability)) return false;
    if (!askInt("Вероятность", "Вероятность (1–5): ", 1, 5, probability)) return false;
    if (!askInt("Ущерб", "Ущерб (1–5): ", 1, 5, damage)) return false;
    result = Risk(0, asset, threat, vulnerability, probability, damage);
    return true;
}


void actionCreate(RiskFile& file) {
    if (file.exists()) {
        if (!askYesNo("Файл уже существует, его содержимое будет удалено. Продолжить? (д/н): ")) {
            printCancel();
            return;
        }
    }
    int n = 0;
    if (!askInt("Количество записей", "Сколько записей ввести (1–100): ", 1, 100, n)) {
        printCancel();
        return;
    }
    RiskFile tmp(file.tempName());  // Записи сначала пишем во временный файл: если ввод отменят, старый файл останется как был.
    tmp.clear();
    for (int i = 1; i <= n; i++) {
        cout << "Запись " << i << " из " << n << ":\n";
        Risk r;
        if (!inputRisk(r)) {
            remove(tmp.getName().c_str());
            printCancel();
            return;
        }
        tmp.add(r);
    }
    file.clearDetails();
    file.replaceWith(tmp.getName());
    cout << "Файл " << file.getName() << " создан. Записано записей: " << n << ".\n";
}

void actionView(RiskFile& file) {
    int n = file.printAll();
    if (n == 0) {
        cout << "Файл " << file.getName() << " пуст. Добавьте записи (пункт 1 или 3).\n";
    } else {
        cout << "Всего записей: " << n << ".\n";
    }
}

void actionAdd(RiskFile& file) {
    file.requireExists();
    file.count();                 // заранее проверяем формат файла, чтобы не вводить запись зря
    Risk r;
    if (!inputRisk(r)) {
        printCancel();
        return;
    }
    int id = file.add(r);
    cout << "Запись №" << id << " добавлена. Величина риска: " << r.getLevel()
         << " (" << categoryWord(r.getCategory()) << ").\n";
    if (askYesNo("Показать записи? (д/н): ")) {
        file.printAll();
    }
}

bool chooseRecord(RiskFile& file, Risk& found) {  // Спрашивает номер записи и находит её в файле. false - если отменили или записи нет.
    int id = 0;
    if (!askInt("Номер записи", "Номер записи: ", 1, 1000000, id)) {
        printCancel();
        return false;
    }
    if (!file.read(id, found)) {
        cout << "Записи с номером " << id << " нет. Операция отменена.\n";
        return false;
    }
    found.printCard();
    return true;
}

void actionMeasure(RiskFile& file) {
    Risk risk;
    if (!chooseRecord(file, risk)) {
        return;
    }

    RiskMeasure measure = file.readMeasure(risk.getId());
    const bool wasDone = measure.done;
    if (!measure.text.empty()) {
        cout << "Мера: " << measure.text << "\n";
    }
    cout << "Статус: " << measureStatus(measure) << "\n";
    cout << "1. Ввести текст меры\n";
    if (!measure.text.empty()) {
        cout << "2. Изменить статус\n";
    }
    cout << "0. Назад\n";
    const int choice = inputMenu("Ваш выбор: ", 0, measure.text.empty() ? 1 : 2);
    if (choice == 0) {
        return;
    }
    if (choice == 1) {
        if (!askText("Мера", "Текст меры: ", MEASURE_MAX_CHARS, measure.text)) {
            return;
        }
    } else {
        cout << "1. Запланирована\n2. Выполнена\n0. Назад\n";
        const int status = inputMenu("Статус: ", 0, 2);
        if (status == 0) {
            return;
        }
        measure.done = status == 2;
    }
    if (measure.done && !wasDone) {
        int probability;
        int damage;
        if (!askInt("Вероятность", "Новая вероятность (1–5): ", 1, 5, probability) ||
            !askInt("Ущерб", "Новый ущерб (1–5): ", 1, 5, damage)) {
            printCancel();
            return;
        }
        const int level = file.completeMeasure(risk.getId(), measure, probability, damage);
        cout << "Новая величина риска: " << level
             << " (" << categoryWord(Risk::categoryOf(level)) << ").\n";
    } else {
        file.saveMeasure(risk.getId(), measure);
    }
    cout << "Мера сохранена. Статус: " << measureStatus(measure) << "\n";
}

void actionEdit(RiskFile& file) {
    file.requireExists();
    Risk r;
    if (!chooseRecord(file, r)) {
        return;
    }
    cout << "Какое поле изменить?\n"
         << " 1 – актив   2 – угроза   3 – уязвимость\n"
         << " 4 – вероятность   5 – ущерб   0 – отмена\n";
    int field = inputMenu("Ваш выбор: ", 0, 5);
    if (field == 0) {
        printCancel();
        return;
    }
    Risk edited = r;                  // меняем копию, файл пока не трогаем
    string text;
    int number = 0;
    if (field == 1) {
        if (!askText("Актив", "Новое наименование актива (до 50 символов): ", ASSET_MAX_CHARS, text)) { printCancel(); return; }
        edited.setAsset(text);
    } else if (field == 2) {
        if (!askText("Угроза", "Новая угроза (до 100 символов): ", THREAT_MAX_CHARS, text)) { printCancel(); return; }
        edited.setThreat(text);
    } else if (field == 3) {
        if (!askText("Уязвимость", "Новая уязвимость (до 100 символов): ", VULN_MAX_CHARS, text)) { printCancel(); return; }
        edited.setVulnerability(text);
    } else if (field == 4) {
        if (!askInt("Вероятность", "Новая вероятность (1–5): ", 1, 5, number)) { printCancel(); return; }
        edited.setScores(number, r.getDamage());
    } else {
        if (!askInt("Ущерб", "Новый ущерб (1–5): ", 1, 5, number)) { printCancel(); return; }
        edited.setScores(r.getProbability(), number);
    }
    if (!askYesNo("Сохранить изменения? (д/н): ")) {
        printCancel();
        return;
    }
    file.update(edited);
    cout << "Запись №" << edited.getId() << " изменена. Величина риска пересчитана: "
         << edited.getLevel() << " (" << categoryWord(edited.getCategory()) << ").\n";
}

void actionDelete(RiskFile& file) {
    file.requireExists();
    Risk r;
    if (!chooseRecord(file, r)) {
        return;
    }
    if (!askYesNo("Удалить запись №" + to_string(r.getId()) + "? (д/н): ")) {
        printCancel();
        return;
    }
    file.remove(r.getId());
    cout << "Запись №" << r.getId() << " удалена.\n";
}

void actionSearch(RiskFile& file) {
    file.requireExists();
    string key;
    if (!askText("Ключ поиска", "Часть названия актива (регистр учитывается): ", ASSET_MAX_CHARS, key)) {
        printCancel();
        return;
    }
    int n = file.search(key);
    if (n == 0) {
        cout << "Записей с таким названием актива не найдено.\n";
    } else {
        cout << "Найдено записей: " << n << ".\n";
    }
}

void printList(const vector<Risk>& list, int total) {
    if (list.empty()) {
        cout << "Подходящих записей нет.\n";
        return;
    }
    Risk::printHeader();
    for (const Risk& r : list) {
        r.print();
    }
    cout << "Показано записей: " << list.size() << " из " << total << ". Файл не изменён.\n";
}

void actionSort(RiskFile& file) {
    file.requireExists();
    cout << "Поле: 1 – номер, 2 – актив, 3 – вероятность, 4 – ущерб, 5 – величина риска\n";
    int field = inputMenu("Ваш выбор: ", 1, 5);
    cout << "Направление: 1 – по возрастанию, 2 – по убыванию\n";
    int direction = inputMenu("Ваш выбор: ", 1, 2);

    vector<Risk> list = file.readAll();      // здесь нужен контейнер
    sortRisks(list, field, direction == 1);
    printList(list, static_cast<int>(list.size()));
}

void actionFilter(RiskFile& file) {
    file.requireExists();
    cout << "Условие: 1 – по категории, 2 – по величине риска не ниже\n";
    int condition = inputMenu("Ваш выбор: ", 1, 2);
    int value = 0;
    vector<Risk> all = file.readAll();
    vector<Risk> result;
    if (condition == 1) {
        if (!askInt("Категория", "Категория (1 – низкий, 2 – средний, 3 – высокий, 4 – критичный): ", 1, 4, value)) {
            printCancel();
            return;
        }
        result = filterByCategory(all, value);
    } else {
        if (!askInt("Величина риска", "Минимальная величина риска (1–25): ", 1, 25, value)) {
            printCancel();
            return;
        }
        result = filterByMinLevel(all, value);
    }
    printList(result, static_cast<int>(all.size()));
}

void actionMakeReport(RiskFile& file, RiskFile& report) {
    file.requireExists();
    int threshold = 10;
    if (!askInt("Порог", "Порог приемлемости (1–25, Enter – 10): ", 1, 25, threshold, true, 10)) {
        printCancel();
        return;
    }
    int n = file.exportTo(report.getName(), threshold);
    if (n == 0) {
        cout << "Файл " << report.getName() << " сформирован, записей не ниже порога нет.\n";
    } else {
        cout << "Файл " << report.getName() << " сформирован. Записей: " << n
             << ". Исходный файл не изменён.\n";
    }
}

void actionViewReport(RiskFile& report) {
    int n = report.printAll();
    if (n == 0) {
        cout << "Файл " << report.getName() << " пуст.\n";
    } else {
        cout << "Записей в отчёте: " << n << ".\n";
    }
}

void actionSummary(RiskFile& file) {
    Summary s = file.summarize();
    if (s.total == 0) {
        cout << "Файл " << file.getName() << " пуст. Добавьте записи (пункт 1 или 3).\n";
        return;
    }
    cout << "Категория    Записей   Доля\n";
    for (int c = CAT_LOW; c <= CAT_CRITICAL; c++) {
        int percent = (s.counts[c] * 100 + s.total / 2) / s.total;    // округление до целого
        cout << padRight(categoryName(c), 12)
             << padLeft(to_string(s.counts[c]), 8)
             << padLeft(to_string(percent), 6) << " %\n";
    }
    cout << "Всего записей: " << s.total << ".\n"
         << "Наибольшая величина риска: " << s.maxLevel << " (запись №" << s.maxId << ").\n";
}


bool login(const Auth& auth) {
    for (int attempt = 1; attempt <= 3; attempt++) {
        string name = inputText("Логин: ", 20);
        string password = inputText("Пароль: ", 20);
        if (auth.check(name, password)) {
            cout << "Вход выполнен.\n";
            return true;
        }
        cout << "Неверный логин или пароль. Осталось попыток: " << 3 - attempt << "\n";
    }
    cout << "Вход не выполнен. Доступ к записям закрыт.\n";
    return false;
}

void firstSetup(Auth& auth) {
    cout << "Учётные данные не настроены. Создайте пользователя.\n";
    string name = inputText("Логин (до 20 символов): ", 20);
    while (true) {
        string password = inputText("Пароль (до 20 символов): ", 20);
        string again = inputText("Повторите пароль: ", 20);
        if (password == again) {
            auth.addUser(name, password);
            cout << "Пользователь создан.\n";
            return;
        }
        cout << "Пароли не совпали. Попробуйте ещё раз.\n";
    }
}


int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);   // чтобы русские буквы показывались нормально
    SetConsoleCP(CP_UTF8);
#endif
    printBanner();
    try {
        Auth auth;
        if (!auth.hasUsers()) {
            firstSetup(auth);
        }
        if (!login(auth)) {
            return 1;
        }

        RiskFile file("risks.dat", "Создайте его пунктом 1.");
        RiskFile report("report.dat", "Сформируйте его пунктом 9.");
        const char* names[] = {"", "создание файла", "просмотр записей", "добавление записи",
                               "изменение записи", "удаление записи", "поиск", "сортировка",
                               "фильтрация", "формирование файла отчёта", "просмотр файла отчёта",
                               "сводка по категориям", "мера по снижению риска"};

        while (true) {
            printMenu();
            int choice = inputMenu("Ваш выбор: ", 0, 12);
            if (choice == 0) {
                break;
            }
            try {
                switch (choice) {
                    case 1:  actionCreate(file); break;
                    case 2:  actionView(file); break;
                    case 3:  actionAdd(file); break;
                    case 4:  actionEdit(file); break;
                    case 5:  actionDelete(file); break;
                    case 6:  actionSearch(file); break;
                    case 7:  actionSort(file); break;
                    case 8:  actionFilter(file); break;
                    case 9:  actionMakeReport(file, report); break;
                    case 10: actionViewReport(report); break;
                    case 11: actionSummary(file); break;
                    case 12: actionMeasure(file); break;
                }
            } catch (const AppException& e) {
                cout << e.what() << " Не выполнена операция: " << names[choice] << ".\n";  // ошибка прерывает только текущую операцию
            }
        }
        cout << "Работа завершена. Файлы закрыты.\n";
    } catch (const AppException& e) {
        cout << "Работа завершена: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
