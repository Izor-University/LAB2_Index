#include "GuiModel.hpp"
#include "Benchmark.hpp"
#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <utility>

// В прямом обходе корень идёт перед обоими поддеревьями.
// Левее корня в отсортированном массиве находятся меньшие годы.
static int LinkGroups(std::vector<YearGroup>& groups, const DynamicArray<int>& preorder, int& next, int begin,
                      int end, int parent) {
    if (begin >= end) {
        return -1;
    }
    int year = preorder.Get(next++);
    auto it = std::lower_bound(groups.begin() + begin, groups.begin() + end, year,
                               [](const YearGroup& group, int value) { return group.year < value; });
    if (it == groups.begin() + end || it->year != year) {
        throw std::logic_error("Ошибка обхода дерева");
    }
    int node = static_cast<int>(it - groups.begin());
    it->parent = parent;
    it->left = LinkGroups(groups, preorder, next, begin, node, node);
    it->right = LinkGroups(groups, preorder, next, node + 1, end, node);
    return node;
}

void GuiModel::Replace(DynamicArray<Student> records) {
    // Такое же дерево ключей, как у StudentAvlIndex по году, без доступа к его закрытым узлам.
    AVLTree<int> years;
    for (const Student& record : records) {
        years.Insert(BirthYear(record));
    }
    std::vector<YearGroup> groups;
    for (int year : years.Values()) {
        groups.push_back({year, 0});
    }
    int next = 0;
    int newRoot = LinkGroups(groups, years.Values(TraversalOrder::RootLeftRight), next, 0,
                             static_cast<int>(groups.size()), -1);
    for (const Student& record : records) {
        int year = BirthYear(record);
        int node = newRoot;
        while (groups[node].year != year) {
            node = year < groups[node].year ? groups[node].left : groups[node].right;
        }
        ++groups[node].count;
    }

    students = std::move(records);
    yearGroups = std::move(groups);
    height = years.GetHeight();
    root = newRoot;
    for (auto& pair : indexes) {
        for (auto& index : pair) {
            index.reset();
        }
    }
    ClearSearch();
}

void GuiModel::Change(int position, const Student& student) {
    student.Validate();
    for (int i = 0; i < students.GetSize(); ++i) {
        if (i != position && students[i].GetID() == student.GetID()) {
            throw std::invalid_argument("Этот ID уже есть в списке. Укажите другой.");
        }
    }
    DynamicArray<Student> copy(students);
    if (position == -1) {
        copy.PushBack(student);
    } else {
        copy.Set(position, student);
    }
    Replace(std::move(copy));
}

void GuiModel::Remove(int position) {
    DynamicArray<Student> copy(students);
    copy.RemoveAt(position);
    Replace(std::move(copy));
}

void GuiModel::ClearSearch() {
    result = {};
    filtered = false;
}

void GuiModel::Find(const Query& query, bool sorted) {
    IndexField field = FieldFor(query);
    auto& index = indexes[sorted][field == IndexField::YearAndSurname];
    if (!index) {
        if (sorted) {
            index = std::make_unique<StudentSortedIndex>(students, field);
        } else {
            index = std::make_unique<StudentAvlIndex>(students, field);
        }
    }
    DynamicArray<int> rows = Search(*index, query);
    if (!CheckResults(students, query, rows)) {
        throw std::logic_error("Не удалось подтвердить результат.");
    }
    result = std::move(rows);
    filtered = true;
}

std::vector<int> GuiModel::Trace(int year, bool sorted) const {
    std::vector<int> path;
    if (sorted) {
        // Шаги LowerBound, включая продолжение поиска при равенстве.
        int first = 0, last = static_cast<int>(yearGroups.size());
        while (first < last) {
            int middle = first + (last - first) / 2;
            path.push_back(middle);
            if (yearGroups[middle].year < year) {
                first = middle + 1;
            } else {
                last = middle;
            }
        }
    } else {
        int node = root;
        while (node != -1) {
            path.push_back(node);
            if (yearGroups[node].year == year) {
                break;
            }
            node = year < yearGroups[node].year ? yearGroups[node].left : yearGroups[node].right;
        }
    }
    return path;
}

Experiment Measure(int count, unsigned seed, IndexField field) {
    std::ostringstream csv, summary;
    RunBenchmark(csv, summary, count, seed, field);
    Experiment data{csv.str(), count, seed, field};
    std::istringstream input(data.csv);
    std::string row;
    std::getline(input, row);
    int samples[6] = {};
    while (std::getline(input, row)) {
        std::istringstream fields(row);
        std::string cell[8];
        for (auto& value : cell) {
            if (!std::getline(fields, value, ',')) {
                throw std::runtime_error("Ошибка чтения замеров");
            }
        }
        int order = cell[3] == "ascending" ? 0 : cell[3] == "descending" ? 1 : 2;
        int i = order * 2 + (cell[5] == "avl" ? 0 : 1);
        data.averages[i] += std::stod(cell[6]);
        ++samples[i];
    }
    for (int i = 0; i < 6; ++i) {
        if (samples[i] != 3) {
            throw std::runtime_error("Не хватает данных сравнения");
        }
        data.averages[i] /= samples[i];
    }
    return data;
}

DynamicArray<Student> DemoStudents() {
    const char* last[] = {"Соколова", "Волков", "Иванова",   "Орлов",   "Петрова", "Смирнов",
                          "Морозова", "Белов",  "Зайцева",   "Новиков", "Козлова", "Лебедев",
                          "Фёдорова", "Крылов", "Кузнецова", "Миронов"};
    const char* first[] = {"Анна",  "Михаил", "София",    "Артём", "Мария",   "Даниил", "Елена", "Илья",
                           "Алиса", "Егор",   "Виктория", "Лев",   "Варвара", "Иван",   "Дарья", "Андрей"};
    const char* groups[] = {"ИУ-21", "ПИ-22", "ИВТ-23", "ИУ-22", "ПИ-21", "ИВТ-21", "ИУ-23", "ПИ-23"};
    const int years[] = {2003, 2001, 2005, 2000, 2002, 2004, 2006, 2003, 2002, 2003, 2004, 2005,
                         2001, 2002, 2002, 2003, 2004, 2003, 2005, 2003, 2004, 2004, 2001, 2003};
    DynamicArray<Student> data;
    for (int i = 0; i < 48; ++i) {
        int date = years[i % 24] * 10000 + ((i * 7 + 2) % 12 + 1) * 100 + (i * 11 + 13) % 28 + 1;
        data.PushBack(
            Student(1001 + i, first[(i + i / 16 * 6) % 16], "", last[i % 16], date, groups[(i + i / 8) % 8]));
    }
    return data;
}
