#include "Sorting.h"
#include <algorithm>

using namespace std;

static int compareBy(const Risk& a, const Risk& b, int field) {  // Сравнение по выбранному полю
    switch (field) {
        case SORT_ID:          return a.getId() - b.getId();
        case SORT_ASSET:       return a.getAsset().compare(b.getAsset());
        case SORT_PROBABILITY: return a.getProbability() - b.getProbability();
        case SORT_DAMAGE:      return a.getDamage() - b.getDamage();
        case SORT_LEVEL:       return a.getLevel() - b.getLevel();
        default:               return 0;
    }
}

void sortRisks(vector<Risk>& list, int field, bool ascending) {
    stable_sort(list.begin(), list.end(),  // Сохраняет порядок при равных значениях
        [field, ascending](const Risk& a, const Risk& b) {
            int result = compareBy(a, b, field);
            return ascending ? result < 0 : result > 0;
        });
}

vector<Risk> filterByCategory(const vector<Risk>& list, int category) {
    vector<Risk> result;
    for (const Risk& r : list) {
        if (r.getCategory() == category) {
            result.push_back(r);
        }
    }
    return result;
}

vector<Risk> filterByMinLevel(const vector<Risk>& list, int minLevel) {
    vector<Risk> result;
    for (const Risk& r : list) {
        if (r.getLevel() >= minLevel) {
            result.push_back(r);
        }
    }
    return result;
}
