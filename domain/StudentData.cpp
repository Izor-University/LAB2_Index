#include "StudentData.hpp"
#include "Serialization.hpp"

#include <random>
#include <stdexcept>
#include <utility>

int BirthYear(const Student& student) {
    return student.GetBirthDate() / 10000;
}

DynamicArray<Student> ReadStudents(std::istream& in) {
    if (ReadLine(in) != "LAB2-STUDENTS 1") {
        throw std::invalid_argument("Неверный заголовок файла студентов");
    }

    int count = 0;
    DecodeValue(ReadLine(in), count);
    if (count < 0) {
        throw std::invalid_argument("Количество записей не может быть отрицательным");
    }

    DynamicArray<Student> students;
    for (int i = 0; i < count; ++i) {
        Student student;
        DecodeValue(ReadLine(in), student);
        students.PushBack(student);
    }
    in >> std::ws;
    if (in.bad() || !in.eof()) {
        throw std::invalid_argument("Лишние данные или ошибка чтения файла");
    }
    return students;
}

void WriteStudents(std::ostream& out, const DynamicArray<Student>& students) {
    out << "LAB2-STUDENTS 1\n" << students.GetSize() << '\n';
    for (const Student& student : students) {
        out << student << '\n';
    }
    if (!out) {
        throw std::runtime_error("Не удалось записать файл студентов");
    }
}

DynamicArray<Student> GenerateStudents(int count, unsigned seed, InputOrder order) {
    if (count < 0) {
        throw std::invalid_argument("Количество записей не может быть отрицательным");
    }

    const char* surnames[] = {
        "Abramov", "Belov", "Ivanov", "Morozov", "Orlov", "Petrov", "Smirnov", "Volkov"
    };
    constexpr int surnameCount = 8;
    constexpr int yearCount = 30;
    DynamicArray<Student> students;
    students.Reserve(count);
    for (int i = 0; i < count; ++i) {
        int key = static_cast<int>(static_cast<long long>(i) * yearCount * surnameCount / count);
        int year = 1980 + key / surnameCount;
        students.PushBack(Student(i + 1, "Alex", "", surnames[key % surnameCount],
                                   year * 10000 + 101, "IT"));
    }

    if (order == InputOrder::Descending) {
        for (int i = 0; i < count / 2; ++i) {
            std::swap(students[i], students[count - 1 - i]);
        }
    } else if (order == InputOrder::Shuffled) {
        std::mt19937 generator(seed);
        for (int i = count - 1; i > 0; --i) {
            std::uniform_int_distribution<int> choose(0, i);
            std::swap(students[i], students[choose(generator)]);
        }
    }
    return students;
}
