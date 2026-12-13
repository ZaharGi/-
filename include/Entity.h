#pragma once

class Entity {  // Базовый класс для записей с номером
protected:
    int id;

public:
    Entity(int id = 0) : id(id) {}
    virtual ~Entity() {}

    int getId() const { return id; }
    void setId(int newId) { id = newId; }
};
