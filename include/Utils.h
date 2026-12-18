#pragma once
#include <iostream>
#include <string>
#include "AppException.h"

using namespace std;

int utf8Length(const string& s);                      // длина в символах, а не в байтах
string padRight(const string& s, int width);     // дополнить пробелами справа
string padLeft(const string& s, int width);      // дополнить пробелами слева
string shortText(const string& s, int maxChars); // обрезать текст для таблицы
string trim(const string& s);                    // убрать пробелы по краям

void writeString(ostream& out, const string& s, size_t bytes);
string readString(istream& in, size_t bytes);
void writeInt(ostream& out, int value);
void readInt(istream& in, int& value);

int inputMenu(const string& prompt, int minValue, int maxValue);  // Повторяет запрос при неверном пункте

string inputText(const string& prompt, int maxChars);  // Строка без права отмены (логин и пароль).

bool askInt(const string& field, const string& prompt, int minValue, int maxValue,
            int& value, bool hasDefault = false, int defaultValue = 0);  // Возвращает false при отмене
bool askText(const string& field, const string& prompt, int maxChars, string& value);

bool askYesNo(const string& prompt);  // Вопрос "да или нет" (д/н)
