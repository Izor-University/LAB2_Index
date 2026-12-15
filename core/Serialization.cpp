#include "Serialization.hpp"
#include <limits>

void DecodeValue(const std::string& text, std::string& value) {
    value = text;
}

std::string ReadLine(std::istream& in) {
    std::string result;
    char value;
    while (in.get(value) && value != '\n') {
        if (value != '\r') {
            result.push_back(value);
        }
    }
    return result;
}

void WriteValue(std::ostream& out, const std::string& text) {
    out << text.size() << ' ';
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
    out << ' ';
}

std::size_t ReadSize(std::istream& in) {
    in >> std::ws;
    int next = in.peek();
    if (next < '0' || next > '9') {
        throw std::invalid_argument("Expected nonnegative size");
    }
    std::size_t result = 0;
    while ((next = in.peek()) >= '0' && next <= '9') {
        std::size_t digit = static_cast<std::size_t>(in.get() - '0');
        if (result > (std::numeric_limits<std::size_t>::max() - digit) / 10) {
            throw std::invalid_argument("Size is too large");
        }
        result = result * 10 + digit;
    }
    return result;
}

std::string ReadValue(std::istream& in) {
    std::size_t length = ReadSize(in);
    char separator;
    if (!in.get(separator) || separator != ' ') {
        throw std::invalid_argument("Invalid value length");
    }
    std::string result;
    for (std::size_t i = 0; i < length; ++i) {
        char value;
        if (!in.get(value)) {
            throw std::invalid_argument("Truncated value");
        }
        result.push_back(value);
    }
    if (in.peek() == std::char_traits<char>::eof() && in.eof()) {
        return result;
    }
    if (!in.get(separator) || separator != ' ') {
        throw std::invalid_argument("Missing value separator");
    }
    return result;
}
