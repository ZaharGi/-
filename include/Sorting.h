#pragma once
#include <vector>
#include "Risk.h"

using namespace std;

enum SortField {  // Поля сортировки
    SORT_ID = 1,
    SORT_ASSET = 2,
    SORT_PROBABILITY = 3,
    SORT_DAMAGE = 4,
    SORT_LEVEL = 5
};

void sortRisks(vector<Risk>& list, int field, bool ascending);  // Стабильная сортировка по полю и направлению

vector<Risk> filterByCategory(const vector<Risk>& list, int category);
vector<Risk> filterByMinLevel(const vector<Risk>& list, int minLevel);
