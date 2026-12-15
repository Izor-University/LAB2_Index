#ifndef LAB2_GUI_MODEL_HPP
#define LAB2_GUI_MODEL_HPP

#include "StudentIndex.hpp"
#include <array>
#include <memory>
#include <string>
#include <vector>

struct YearGroup {
    int year;
    int count;
    int left = -1;
    int right = -1;
    int parent = -1;
};

// Позиции в yearGroups относятся к упорядоченным ключам, а не к студентам.
class GuiModel {
    DynamicArray<Student> students;
    DynamicArray<int> result;
    std::unique_ptr<IDictionary<IndexKey>> indexes[2][2];
    std::vector<YearGroup> yearGroups;
    int root = -1;
    int height = 0;
    bool filtered = false;

public:
    void Replace(DynamicArray<Student> records);
    void Change(int position, const Student& student);
    void Remove(int position);
    void Find(const Query& query, bool sorted);
    void ClearSearch();
    bool Filtered() const { return filtered; }
    const DynamicArray<Student>& Records() const { return students; }
    int Count() const { return filtered ? result.GetSize() : students.GetSize(); }
    int Position(int row) const { return filtered ? result.Get(row) : row; }
    const std::vector<YearGroup>& Years() const { return yearGroups; }
    int Root() const { return root; }
    int Height() const { return height; }
    std::vector<int> Trace(int year, bool sorted) const;
};

struct Experiment {
    std::string csv;
    int count = 0;
    unsigned seed = 0;
    IndexField field = IndexField::Year;
    std::array<double, 6> averages{};
};

Experiment Measure(int count, unsigned seed, IndexField field);
DynamicArray<Student> DemoStudents();

#endif
