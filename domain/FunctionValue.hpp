#ifndef FUNCTION_VALUE_HPP
#define FUNCTION_VALUE_HPP

#include <istream>
#include <ostream>
#include <stdexcept>

inline int IdentityFunction(int value) {
    return value;
}
inline int HalfFunction(int value) {
    return value / 2;
}
inline int SignFunction(int value) {
    return (value > 0) - (value < 0);
}

class FunctionValue {
private:
    int id;
    int (*function)(int);

public:
    explicit FunctionValue(int id = 1) : id(id), function(&IdentityFunction) {
        if (id == 2) {
            function = &HalfFunction;
        } else if (id == 3) {
            function = &SignFunction;
        } else if (id != 1) {
            throw std::invalid_argument("Unknown function ID");
        }
    }
    int GetID() const {
        return id;
    }
    auto GetPointer() const {
        return function;
    }
    int Apply(int value) const {
        return function(value);
    }
    bool operator<(const FunctionValue& other) const {
        return id < other.id;
    }
    bool operator==(const FunctionValue& other) const {
        return id == other.id;
    }
    friend std::ostream& operator<<(std::ostream& out, const FunctionValue& value) {
        return out << value.id;
    }
    friend std::istream& operator>>(std::istream& in, FunctionValue& value) {
        int id;
        if (in >> id) {
            value = FunctionValue(id);
        }
        return in;
    }
};

#endif // FUNCTION_VALUE_HPP
