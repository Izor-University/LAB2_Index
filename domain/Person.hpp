#ifndef PERSON_HPP
#define PERSON_HPP

#include <string>
#include "Serialization.hpp"
#include <stdexcept>

inline bool IsValidDate(int date) {
    int year = date / 10000;
    int month = date / 100 % 100;
    int day = date % 100;
    if (year < 1 || month < 1 || month > 12 || day < 1) {
        return false;
    }
    int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && (year % 400 == 0 || (year % 4 == 0 && year % 100 != 0))) {
        ++days[1];
    }
    return day <= days[month - 1];
}

class Person {
protected:
    int id;
    std::string firstName;
    std::string middleName;
    std::string lastName;
    int birthDate;

public:
    Person() : id(0), birthDate(20000101) {}
    Person(int id, const std::string& first, const std::string& middle, const std::string& last, int date)
        : id(id), firstName(first), middleName(middle), lastName(last), birthDate(date) {
        Validate();
    }
    virtual ~Person() = default;
    void Validate() const {
        if (id < 0 || firstName.empty() || lastName.empty() || !IsValidDate(birthDate)) {
            throw std::invalid_argument("Invalid person ID, name or birth date");
        }
    }
    int GetID() const {
        return id;
    }
    int GetBirthDate() const {
        return birthDate;
    }
    const std::string& GetFirstName() const {
        return firstName;
    }
    const std::string& GetMiddleName() const {
        return middleName;
    }
    const std::string& GetLastName() const {
        return lastName;
    }
    bool operator<(const Person& other) const {
        Validate();
        other.Validate();
        return id < other.id;
    }
    bool operator==(const Person& other) const {
        return id == other.id;
    }
};

class Student : public Person {
private:
    std::string group;

public:
    Student() = default;
    Student(int id, const std::string& first, const std::string& middle, const std::string& last, int date,
            const std::string& group)
        : Person(id, first, middle, last, date), group(group) {}
    const std::string& GetGroup() const {
        return group;
    }
};

class Teacher : public Person {
private:
    std::string department;

public:
    Teacher() = default;
    Teacher(int id, const std::string& first, const std::string& middle, const std::string& last, int date,
            const std::string& department)
        : Person(id, first, middle, last, date), department(department) {}
    const std::string& GetDepartment() const {
        return department;
    }
};

inline void WritePerson(std::ostream& out, const Person& person, const std::string& extra) {
    person.Validate();
    out << person.GetID() << ' ' << person.GetBirthDate() << ' ';
    WriteValue(out, person.GetFirstName());
    WriteValue(out, person.GetMiddleName());
    WriteValue(out, person.GetLastName());
    WriteValue(out, extra);
}
inline void ReadPerson(std::istream& in, int& id, int& date, std::string& first, std::string& middle,
                       std::string& last, std::string& extra) {
    if (!(in >> id >> date)) {
        throw std::invalid_argument("Invalid person data");
    }
    first = ReadValue(in);
    middle = ReadValue(in);
    last = ReadValue(in);
    extra = ReadValue(in);
}
inline std::ostream& operator<<(std::ostream& out, const Student& student) {
    WritePerson(out, student, student.GetGroup());
    return out;
}
inline std::istream& operator>>(std::istream& in, Student& student) {
    int id, date;
    std::string first, middle, last, group;
    ReadPerson(in, id, date, first, middle, last, group);
    student = Student(id, first, middle, last, date, group);
    return in;
}
inline std::ostream& operator<<(std::ostream& out, const Teacher& teacher) {
    WritePerson(out, teacher, teacher.GetDepartment());
    return out;
}
inline std::istream& operator>>(std::istream& in, Teacher& teacher) {
    int id, date;
    std::string first, middle, last, department;
    ReadPerson(in, id, date, first, middle, last, department);
    teacher = Teacher(id, first, middle, last, date, department);
    return in;
}

#endif // PERSON_HPP
