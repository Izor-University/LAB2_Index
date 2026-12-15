#ifndef STUDENT_INDEX_HPP
#define STUDENT_INDEX_HPP

#include "Indexes.hpp"
#include "StudentData.hpp"
#include <string>

enum class IndexField { Year, YearAndSurname };
enum class QueryKind { Year, YearAndSurname, YearRange };

struct IndexKey {
    int year = 0;
    std::string surname;

    bool operator<(const IndexKey& other) const;
};

struct Query {
    QueryKind kind;
    int firstYear;
    int lastYear;
    std::string surname;
};

class StudentAvlIndex : public AvlIndex<IndexKey> {
public:
    StudentAvlIndex(const DynamicArray<Student>& students, IndexField field);
};

class StudentSortedIndex : public SortedIndex<IndexKey> {
public:
    StudentSortedIndex(const DynamicArray<Student>& students, IndexField field);
};

IndexKey KeyFor(const Student& student, IndexField field);
IndexField FieldFor(const Query& query);
DynamicArray<int> Search(const IDictionary<IndexKey>& index, const Query& query);
bool CheckResults(const DynamicArray<Student>& students, const Query& query,
                  const DynamicArray<int>& positions);

#endif // STUDENT_INDEX_HPP
