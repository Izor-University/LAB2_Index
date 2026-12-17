#include "Benchmark.hpp"
#include "StudentData.hpp"
#include "StudentIndex.hpp"

#include <gtest/gtest.h>
#include <initializer_list>
#include <sstream>
#include <stdexcept>

static DynamicArray<int> Rows(std::initializer_list<int> values) {
    DynamicArray<int> positions;
    for (int value : values) {
        positions.PushBack(value);
    }
    return positions;
}

static DynamicArray<Student> SampleStudents() {
    DynamicArray<Student> students;
    students.PushBack(Student(3, "Anna", "", "Ivanova", 20010102, "IT 1"));
    students.PushBack(Student(9, "Nina", "", "Petrova", 20000103, "IT 1"));
    students.PushBack(Student(7, "Olga", "", "Ivanova", 20010204, "IT 2"));
    students.PushBack(Student(2, "Maria", "", "Belova", 20010305, "IT 2"));
    students.PushBack(Student(1, "Elena", "", "Volkova", 20030406, "IT 2"));
    return students;
}

class IndexTest : public testing::TestWithParam<IndexStorage> {};

INSTANTIATE_TEST_SUITE_P(Storage, IndexTest,
                         testing::Values(IndexStorage::Avl, IndexStorage::SortedArray),
                         [](const testing::TestParamInfo<IndexStorage>& info) {
                             return info.param == IndexStorage::Avl ? "Avl" : "SortedArray";
                         });

TEST_P(IndexTest, YearSearchKeepsAllMatchesAndSourceOrder) {
    const DynamicArray<Student> students = SampleStudents();
    StudentIndex index = BuildStudentIndex(students, IndexField::Year, GetParam());
    EXPECT_EQ(index.GetCount(), 3);
    EXPECT_EQ(Search(index, (Query{QueryKind::Year, 2001, 0, {}})), Rows({0, 2, 3}));
    EXPECT_TRUE(Search(index, (Query{QueryKind::Year, 2002, 0, {}})).Empty());
    EXPECT_EQ(students[0].GetID(), 3);
    EXPECT_EQ(students[1].GetID(), 9);
}

TEST_P(IndexTest, CompositeKeyKeepsMultipleRecordsWithTheSameSurname) {
    const DynamicArray<Student> students = SampleStudents();
    StudentIndex index = BuildStudentIndex(students, IndexField::YearAndSurname, GetParam());
    EXPECT_EQ(index.GetCount(), 4);
    EXPECT_EQ(Search(index, (Query{QueryKind::YearAndSurname, 2001, 0, "Ivanova"})), Rows({0, 2}));
    EXPECT_EQ(Search(index, (Query{QueryKind::YearAndSurname, 2001, 0, "Belova"})), Rows({3}));
    EXPECT_TRUE(Search(index, (Query{QueryKind::YearAndSurname, 2000, 0, "Ivanova"})).Empty());
}

TEST_P(IndexTest, RangeIncludesBothEndpointsAndRejectsReversedYears) {
    const DynamicArray<Student> students = SampleStudents();
    StudentIndex index = BuildStudentIndex(students, IndexField::Year, GetParam());
    EXPECT_EQ(Search(index, (Query{QueryKind::YearRange, 2000, 2001, {}})), Rows({1, 0, 2, 3}));
    EXPECT_EQ(Search(index, (Query{QueryKind::YearRange, 2001, 2001, {}})), Rows({0, 2, 3}));
    EXPECT_TRUE(Search(index, (Query{QueryKind::YearRange, 2002, 2002, {}})).Empty());
    EXPECT_THROW(Search(index, (Query{QueryKind::YearRange, 2003, 2000, {}})), std::invalid_argument);
}

TEST_P(IndexTest, EmptyIndexAndDictionaryOperations) {
    StudentIndex index = BuildStudentIndex(DynamicArray<Student>{}, IndexField::Year, GetParam());
    const IndexKey first{2000, {}};
    const IndexKey second{2001, {}};
    EXPECT_EQ(index.GetCount(), 0);
    EXPECT_TRUE(index.FindRange(first, second).Empty());
    EXPECT_FALSE(index.ContainsKey(first));
    EXPECT_THROW(index.Get(first), std::out_of_range);
    EXPECT_THROW(index.Remove(first), std::out_of_range);

    index.Add(second, Rows({2}));
    index.Add(first, Rows({1}));
    index.Add(first, Rows({3}));
    EXPECT_EQ(index.Get(first), Rows({1}));
    EXPECT_EQ(index.GetCount(), 2);
    EXPECT_GE(index.GetCapacity(), index.GetCount());
    EXPECT_EQ(index.FindRange(first, second), Rows({1}));
    index.Remove(first);
    EXPECT_FALSE(index.ContainsKey(first));
    EXPECT_EQ(index.Get(second), Rows({2}));
}

TEST(StudentIndex, BothMethodsAgreeWithLinearSearchOnGeneratedInput) {
    const DynamicArray<Student> students = GenerateStudents(1500, 42, InputOrder::Shuffled);
    const StudentIndex avl = BuildStudentIndex(students, IndexField::Year, IndexStorage::Avl);
    const StudentIndex sorted = BuildStudentIndex(students, IndexField::Year, IndexStorage::SortedArray);
    for (int year : {1979, 1980, 1984, 1995, 2009, 2010}) {
        Query query{QueryKind::YearRange, year, year + 1, {}};
        DynamicArray<int> results = Search(avl, query);
        EXPECT_TRUE(CheckResults(students, query, results));
        EXPECT_EQ(results, Search(sorted, query));
    }
    Query year{QueryKind::Year, 1980, 0, {}};
    EXPECT_FALSE(CheckResults(students, year, Rows({-1})));
    EXPECT_FALSE(CheckResults(students, year, {}));
}

TEST(StudentData, FileRoundTripPreservesUtf8AndInputOrder) {
    DynamicArray<Student> students = SampleStudents();
    students.PushBack(Student(10, u8"Анна", u8"Игоревна", u8"Иванова", 20000229, u8"ИУ 2"));
    std::stringstream stream;
    WriteStudents(stream, students);
    DynamicArray<Student> loaded = ReadStudents(stream);

    ASSERT_EQ(loaded.GetSize(), students.GetSize());
    for (int i = 0; i < students.GetSize(); ++i) {
        EXPECT_EQ(loaded[i].GetID(), students[i].GetID());
        EXPECT_EQ(loaded[i].GetBirthDate(), students[i].GetBirthDate());
        EXPECT_EQ(loaded[i].GetFirstName(), students[i].GetFirstName());
        EXPECT_EQ(loaded[i].GetLastName(), students[i].GetLastName());
        EXPECT_EQ(loaded[i].GetMiddleName(), students[i].GetMiddleName());
        EXPECT_EQ(loaded[i].GetGroup(), students[i].GetGroup());
    }
}

TEST(StudentData, ReadsEmptyFileAndRejectsBrokenRecords) {
    std::istringstream empty("LAB2-STUDENTS 1\n0\n");
    EXPECT_TRUE(ReadStudents(empty).Empty());
    std::istringstream wrongHeader("LAB2-STUDENTS 0\n0\n");
    std::istringstream negativeCount("LAB2-STUDENTS 1\n-1\n");
    std::istringstream incomplete("LAB2-STUDENTS 1\n1\n20 20010229\n");
    std::istringstream extra("LAB2-STUDENTS 1\n0\nextra\n");
    EXPECT_THROW(ReadStudents(wrongHeader), std::invalid_argument);
    EXPECT_THROW(ReadStudents(negativeCount), std::invalid_argument);
    EXPECT_THROW(ReadStudents(incomplete), std::invalid_argument);
    EXPECT_THROW(ReadStudents(extra), std::invalid_argument);
}

TEST(StudentData, PreservesExistingFileFormatAndCyrillicIndexKeys) {
    const std::string stored =
        u8"LAB2-STUDENTS 1\n"
        u8"2\n"
        u8"10 20000229 8 Анна 0  14 Иванова 6 ИУ 2 \n"
        u8"11 20001201 8 Нина 0  14 Иванова 6 ИУ 2 \n";
    std::istringstream input(stored);
    DynamicArray<Student> students = ReadStudents(input);
    const StudentIndex avl = BuildStudentIndex(students, IndexField::YearAndSurname, IndexStorage::Avl);
    const StudentIndex sorted = BuildStudentIndex(students, IndexField::YearAndSurname, IndexStorage::SortedArray);
    Query query{QueryKind::YearAndSurname, 2000, 0, u8"Иванова"};

    EXPECT_EQ(Search(avl, query), Rows({0, 1}));
    EXPECT_EQ(Search(sorted, query), Rows({0, 1}));

    std::ostringstream output;
    WriteStudents(output, students);
    EXPECT_EQ(output.str(), stored);
}

TEST(Benchmark, ExportsBothMethodsForEachOrder) {
    std::ostringstream csv;
    std::ostringstream summary;
    RunBenchmark(csv, summary, 250, 17, IndexField::YearAndSurname);

    std::istringstream rows(csv.str());
    std::string row;
    ASSERT_TRUE(std::getline(rows, row));
    EXPECT_EQ(row, "size,seed,key,order,repeat,method,build_ms,distinct_keys");
    for (const char* order : {"ascending", "descending", "shuffled"}) {
        for (int repeat = 1; repeat <= 3; ++repeat) {
            std::string prefix = std::string("250,17,year_surname,") + order + ',' +
                                 std::to_string(repeat) + ',';
            ASSERT_TRUE(std::getline(rows, row));
            EXPECT_EQ(row.find(prefix + "avl,"), 0u);
            ASSERT_TRUE(std::getline(rows, row));
            EXPECT_EQ(row.find(prefix + "binary,"), 0u);
        }
    }
    EXPECT_FALSE(std::getline(rows, row));
}
