#ifndef STUDENT_DATA_HPP
#define STUDENT_DATA_HPP

#include "DynamicArray.hpp"
#include "Person.hpp"

#include <iosfwd>

enum class InputOrder { Ascending, Descending, Shuffled };

int BirthYear(const Student& student);
DynamicArray<Student> ReadStudents(std::istream& in);
void WriteStudents(std::ostream& out, const DynamicArray<Student>& students);
DynamicArray<Student> GenerateStudents(int count, unsigned seed, InputOrder order);

#endif // STUDENT_DATA_HPP
