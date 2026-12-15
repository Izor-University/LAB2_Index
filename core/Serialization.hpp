#ifndef SERIALIZATION_HPP
#define SERIALIZATION_HPP

#include <string>
#include <istream>
#include <ostream>
#include <sstream>
#include <locale>
#include <stdexcept>

void DecodeValue(const std::string& text, std::string& value);
template <class T>
void DecodeValue(const std::string& text, T& value) {
    std::istringstream in(text);
    in.imbue(std::locale::classic());
    if (!(in >> value)) {
        throw std::invalid_argument("Invalid value");
    }
    in >> std::ws;
    if (!in.eof()) {
        throw std::invalid_argument("Trailing characters in value");
    }
}

std::string ReadLine(std::istream& in);
void WriteValue(std::ostream& out, const std::string& text);
std::size_t ReadSize(std::istream& in);
std::string ReadValue(std::istream& in);

#endif // SERIALIZATION_HPP
