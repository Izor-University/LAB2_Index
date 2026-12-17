#include "StudentIndex.hpp"

#include <limits>
#include <stdexcept>

static void ValidateQuery(const Query& query) {
    const int maxYear = std::numeric_limits<int>::max() / 10000;
    if (query.firstYear < 1 || query.firstYear > maxYear) {
        throw std::invalid_argument("Недопустимый год рождения");
    }
    if (query.kind == QueryKind::YearRange &&
        (query.lastYear < query.firstYear || query.lastYear > maxYear)) {
        throw std::invalid_argument("Недопустимый диапазон годов");
    }
    if (query.kind == QueryKind::YearAndSurname && query.surname.empty()) {
        throw std::invalid_argument("Фамилия должна быть непустой");
    }
}

static bool Matches(const Student& student, const Query& query) {
    int year = BirthYear(student);
    if (query.kind == QueryKind::YearRange) {
        return year >= query.firstYear && year <= query.lastYear;
    }
    return year == query.firstYear &&
           (query.kind == QueryKind::Year || student.GetLastName() == query.surname);
}

bool IndexKey::operator<(const IndexKey& other) const {
    if (year != other.year) {
        return year < other.year;
    }
    return surname < other.surname;
}

IndexKey KeyFor(const Student& student, IndexField field) {
    return {BirthYear(student),
            field == IndexField::YearAndSurname ? student.GetLastName() : std::string{}};
}

StudentIndex BuildStudentIndex(const DynamicArray<Student>& students, IndexField field, IndexStorage storage) {
    auto key = [field](const Student& student) { return KeyFor(student, field); };
    using Positions = DynamicArray<int>;
    switch (storage) {
    case IndexStorage::Avl:
        return StudentIndex(students, key, std::make_unique<AVLTree<IndexKey, Positions>>());
    case IndexStorage::SortedArray:
        return StudentIndex(students, key, std::make_unique<SortedDictionary<IndexKey, Positions>>());
    }
    throw std::invalid_argument("Неизвестный способ хранения индекса");
}

IndexField FieldFor(const Query& query) {
    return query.kind == QueryKind::YearAndSurname ? IndexField::YearAndSurname : IndexField::Year;
}

DynamicArray<int> Search(const StudentIndex& index, const Query& query) {
    ValidateQuery(query);
    if (query.kind == QueryKind::YearRange) {
        return index.FindRange({query.firstYear, {}}, {query.lastYear + 1, {}});
    }
    IndexKey key{query.firstYear, query.kind == QueryKind::YearAndSurname ? query.surname : std::string{}};
    const DynamicArray<int>* positions = index.Find(key);
    return positions ? *positions : DynamicArray<int>{};
}

bool CheckResults(const DynamicArray<Student>& students, const Query& query,
                  const DynamicArray<int>& positions) {
    ValidateQuery(query);
    DynamicArray<bool> seen(students.GetSize());
    for (int position : positions) {
        if (position < 0 || position >= students.GetSize() || seen[position] ||
            !Matches(students[position], query)) {
            return false;
        }
        seen[position] = true;
    }
    for (int i = 0; i < students.GetSize(); ++i) {
        if (!seen[i] && Matches(students[i], query)) {
            return false;
        }
    }
    return true;
}
