#include "Utils.h"
using namespace std;


int utf8Length(const string& s) {
    int count = 0;
    for (unsigned char c : s) {
        if ((c & 0xC0) != 0x80) {
            count++;
        }
    }
    return count;
}

string padRight(const string& s, int width) {
    string result = s;
    for (int len = utf8Length(s); len < width; len++) {
        result += ' ';
    }
    return result;
}

string padLeft(const string& s, int width) {
    string result;
    for (int len = utf8Length(s); len < width; len++) {
        result += ' ';
    }
    return result + s;
}

string shortText(const string& s, int maxChars) {
    if (utf8Length(s) <= maxChars) {
        return s;
    }
    string result;
    int count = 0;
    for (size_t i = 0; i < s.size(); i++) {
        unsigned char c = s[i];
        if ((c & 0xC0) != 0x80) {          // начало нового символа
            if (count == maxChars - 1) {
                break;
            }
            count++;
        }
        result += s[i];
    }
    return result + "~";
}

string trim(const string& s) {
    size_t begin = s.find_first_not_of(" \t\r\n");
    if (begin == string::npos) {
        return "";
    }
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(begin, end - begin + 1);
}

void writeString(ostream& out, const string& s, size_t bytes) {
    if (s.size() >= bytes) {
        throw AppException("Строка слишком длинная для записи в файл.");
    }
    string buf = s;
    buf.resize(bytes, '\0');        // добиваем нулями до фиксированной длины
    out.write(buf.data(), bytes);
}

string readString(istream& in, size_t bytes) {
    string buf(bytes, '\0');
    in.read(&buf[0], bytes);
    size_t pos = buf.find('\0');
    if (pos != string::npos) {
        buf.resize(pos);
    }
    return buf;
}

void writeInt(ostream& out, int value) {
    out.write(reinterpret_cast<const char*>(&value), sizeof(value));
}

void readInt(istream& in, int& value) {
    in.read(reinterpret_cast<char*>(&value), sizeof(value));
}


static string readLine() {  // Бросает исключение при конце ввода
    string line;
    if (!getline(cin, line)) {
        throw AppException("Ввод прерван.");
    }
    return trim(line);
}

static bool parseInt(const string& line, int minValue, int maxValue, int& value) {  // Пробует превратить строку в число из диапазона
    try {
        size_t pos = 0;
        int number = stoi(line, &pos);
        if (pos != line.size() || number < minValue || number > maxValue) {
            return false;
        }
        value = number;
        return true;
    } catch (const exception&) {
        return false;      // stoi не смог разобрать строку
    }
}

int inputMenu(const string& prompt, int minValue, int maxValue) {
    while (true) {
        cout << prompt;
        string line = readLine();
        int value = 0;
        if (parseInt(line, minValue, maxValue, value)) {
            return value;
        }
        cout << "Ошибка: нужно ввести число от " << minValue << " до " << maxValue << ".\n";
    }
}

string inputText(const string& prompt, int maxChars) {
    while (true) {
        cout << prompt;
        string line = readLine();
        if (line.empty()) {
            cout << "Ошибка: строка не должна быть пустой.\n";
        } else if (utf8Length(line) > maxChars) {
            cout << "Ошибка: не больше " << maxChars << " символов.\n";
        } else {
            return line;
        }
    }
}

static bool askRetry() {  // После ошибки в поле спрашиваем, повторять ли ввод
    while (true) {
        cout << "Повторить ввод (1) или отменить операцию (0)? ";
        string line = readLine();
        if (line == "1") {
            return true;
        }
        if (line == "0") {
            return false;
        }
    }
}

bool askInt(const string& field, const string& prompt, int minValue, int maxValue,
            int& value, bool hasDefault, int defaultValue) {
    while (true) {
        cout << prompt;
        string line = readLine();
        if (line.empty() && hasDefault) {
            value = defaultValue;
            return true;
        }
        if (parseInt(line, minValue, maxValue, value)) {
            return true;
        }
        cout << "Ошибка в поле «" << field << "»: нужно целое число от "
             << minValue << " до " << maxValue << ".\n";
        if (!askRetry()) {
            return false;
        }
    }
}

bool askText(const string& field, const string& prompt, int maxChars, string& value) {
    while (true) {
        cout << prompt;
        string line = readLine();
        if (line.empty()) {
            cout << "Ошибка в поле «" << field << "»: строка не должна быть пустой.\n";
        } else if (utf8Length(line) > maxChars) {
            cout << "Ошибка в поле «" << field << "»: не больше " << maxChars << " символов.\n";
        } else {
            value = line;
            return true;
        }
        if (!askRetry()) {
            return false;
        }
    }
}

bool askYesNo(const string& prompt) {
    while (true) {
        cout << prompt;
        string line = readLine();
        if (line == "д" || line == "Д" || line == "да" || line == "y" || line == "Y") {
            return true;
        }
        if (line == "н" || line == "Н" || line == "нет" || line == "n" || line == "N") {
            return false;
        }
        cout << "Ответьте «д» или «н».\n";
    }
}
