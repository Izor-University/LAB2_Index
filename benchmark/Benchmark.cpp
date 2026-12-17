#include "Benchmark.hpp"
#include "StudentData.hpp"

#include <chrono>
#include <iomanip>
#include <locale>
#include <ostream>
#include <stdexcept>

static double Milliseconds(std::chrono::steady_clock::time_point start,
                           std::chrono::steady_clock::time_point end) {
    return std::chrono::duration<double, std::milli>(end - start).count();
}

struct Measurement {
    double buildMs;
    int keyCount;
};

static Measurement MeasureBuild(const DynamicArray<Student>& students, IndexField field,
                                const Query& query, IndexStorage storage) {
    auto start = std::chrono::steady_clock::now();
    StudentIndex index = BuildStudentIndex(students, field, storage);
    auto finish = std::chrono::steady_clock::now();
    if (!CheckResults(students, query, Search(index, query))) {
        throw std::logic_error("Индекс вернул ошибочный результат");
    }
    return {Milliseconds(start, finish), index.GetCount()};
}

void RunBenchmark(std::ostream& csv, std::ostream& summary, int count, unsigned seed,
                  IndexField field) {
    if (count < 1) {
        throw std::invalid_argument("Для замера нужна хотя бы одна запись");
    }

    struct OrderCase {
        InputOrder order;
        const char* name;
    };
    const OrderCase cases[] = {
        {InputOrder::Ascending, "ascending"},
        {InputOrder::Descending, "descending"},
        {InputOrder::Shuffled, "shuffled"}
    };
    constexpr int repeats = 3;
    csv.imbue(std::locale::classic());
    csv << std::fixed << std::setprecision(6)
        << "size,seed,key,order,repeat,method,build_ms,distinct_keys\n";

    for (const OrderCase& orderCase : cases) {
        const DynamicArray<Student> students = GenerateStudents(count, seed, orderCase.order);
        const Student& sample = students[students.Size() / 2];
        Query query{field == IndexField::Year ? QueryKind::Year : QueryKind::YearAndSurname,
                    BirthYear(sample), 0, sample.GetLastName()};
        const char* keyName = field == IndexField::Year ? "year" : "year_surname";
        double avlSum = 0.0;
        double sortedSum = 0.0;
        for (int repeat = 1; repeat <= repeats; ++repeat) {
            Measurement avl;
            Measurement sorted;
            if (repeat % 2 == 1) {
                avl = MeasureBuild(students, field, query, IndexStorage::Avl);
                sorted = MeasureBuild(students, field, query, IndexStorage::SortedArray);
            } else {
                sorted = MeasureBuild(students, field, query, IndexStorage::SortedArray);
                avl = MeasureBuild(students, field, query, IndexStorage::Avl);
            }
            if (avl.keyCount != sorted.keyCount) {
                throw std::logic_error("Индексы построены с разным числом ключей");
            }

            csv << count << ',' << seed << ',' << keyName << ',' << orderCase.name << ',' << repeat
                << ",avl," << avl.buildMs << ',' << avl.keyCount << '\n';
            csv << count << ',' << seed << ',' << keyName << ',' << orderCase.name << ',' << repeat
                << ",binary," << sorted.buildMs << ',' << sorted.keyCount << '\n';
            avlSum += avl.buildMs;
            sortedSum += sorted.buildMs;
        }
        summary << orderCase.name << " (среднее из " << repeats << "): АВЛ "
                << avlSum / repeats << " мс, массив " << sortedSum / repeats << " мс\n";
    }
    if (!csv) {
        throw std::runtime_error("Не удалось записать CSV с замерами");
    }
}
