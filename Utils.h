#pragma once
#include <iostream>
#include <string>
#include "AppException.h"

int utf8Length(const std::string& s);                      // длина в символах, а не в байтах
std::string padRight(const std::string& s, int width);     // дополнить пробелами справа
std::string padLeft(const std::string& s, int width);      // дополнить пробелами слева
std::string shortText(const std::string& s, int maxChars); // обрезать текст для таблицы
std::string trim(const std::string& s);                    // убрать пробелы по краям

void writeString(std::ostream& out, const std::string& s, size_t bytes);
std::string readString(std::istream& in, size_t bytes);
void writeInt(std::ostream& out, int value);
void readInt(std::istream& in, int& value);

int inputMenu(const std::string& prompt, int minValue, int maxValue);  // Повторяет запрос при неверном пункте

std::string inputText(const std::string& prompt, int maxChars);  // Строка без права отмены (логин и пароль).

bool askInt(const std::string& field, const std::string& prompt, int minValue, int maxValue,
            int& value, bool hasDefault = false, int defaultValue = 0);  // Возвращает false при отмене
bool askText(const std::string& field, const std::string& prompt, int maxChars, std::string& value);

bool askYesNo(const std::string& prompt);  // Вопрос "да или нет" (д/н)
