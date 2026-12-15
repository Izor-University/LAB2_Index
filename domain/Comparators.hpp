#ifndef COMPARATORS_HPP
#define COMPARATORS_HPP

#include <cmath>
#include <stdexcept>

template <class T>
struct Less {
    bool operator()(const T& left, const T& right) const {
        return left < right;
    }
};

struct DoubleCompare {
    bool operator()(double left, double right) const {
        if (!std::isfinite(left) || !std::isfinite(right)) {
            throw std::invalid_argument("Only finite numbers are allowed");
        }
        return left < right;
    }
};

template <>
struct Less<double> : DoubleCompare {};

#endif // COMPARATORS_HPP
