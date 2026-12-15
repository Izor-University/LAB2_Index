#ifndef BENCHMARK_HPP
#define BENCHMARK_HPP

#include "StudentIndex.hpp"
#include <iosfwd>

void RunBenchmark(std::ostream& csv, std::ostream& summary, int count, unsigned seed,
                  IndexField field);

#endif // BENCHMARK_HPP
