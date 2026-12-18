#pragma once
#include <iostream>

using namespace std;

class Printable {  // Интерфейс "можно вывести на экран"
public:
    virtual ~Printable() {}
    virtual void print() const = 0;
};

class FileStorable {  // Интерфейс "можно записать в бинарный файл и прочитать из него"
public:
    virtual ~FileStorable() {}
    virtual void save(ostream& out) const = 0;
    virtual bool load(istream& in) = 0;  // возвращает false, если запись прочитать не удалось (например, конец файла)
};
