#ifndef COMPLEX_HPP
#define COMPLEX_HPP

#include <cmath>
#include <istream>
#include <ostream>
#include <stdexcept>

class Complex {
private:
    double real;
    double imaginary;

public:
    Complex(double realPart = 0, double imaginaryPart = 0) : real(realPart), imaginary(imaginaryPart) {
        if (!std::isfinite(real) || !std::isfinite(imaginary)) {
            throw std::invalid_argument("Complex components must be finite");
        }
    }
    double GetReal() const {
        return real;
    }
    double GetImaginary() const {
        return imaginary;
    }
    bool operator<(const Complex& other) const {
        return real < other.real || (real == other.real && imaginary < other.imaginary);
    }
    bool operator==(const Complex& other) const {
        return real == other.real && imaginary == other.imaginary;
    }
    bool operator!=(const Complex& other) const {
        return !(*this == other);
    }
    bool operator>(const Complex& other) const {
        return other < *this;
    }
    friend std::ostream& operator<<(std::ostream& out, const Complex& value) {
        return out << '(' << value.real << ',' << value.imaginary << ')';
    }
    friend std::istream& operator>>(std::istream& in, Complex& value) {
        char open, comma, close;
        double realPart, imaginaryPart;
        if (!(in >> open >> realPart >> comma >> imaginaryPart >> close) || open != '(' || comma != ',' ||
            close != ')') {
            in.setstate(std::ios::failbit);
            return in;
        }
        value = Complex(realPart, imaginaryPart);
        return in;
    }
};

#endif // COMPLEX_HPP
