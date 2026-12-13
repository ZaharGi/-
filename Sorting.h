#pragma once
#include <vector>
#include "Risk.h"

enum SortField {  // Поля сортировки
    SORT_ID = 1,
    SORT_ASSET = 2,
    SORT_PROBABILITY = 3,
    SORT_DAMAGE = 4,
    SORT_LEVEL = 5
};

void sortRisks(std::vector<Risk>& list, int field, bool ascending);  // Стабильная сортировка по полю и направлению

std::vector<Risk> filterByCategory(const std::vector<Risk>& list, int category);
std::vector<Risk> filterByMinLevel(const std::vector<Risk>& list, int minLevel);
