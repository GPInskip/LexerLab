#include "pch.h"
#include "IString.h"
#include <algorithm>
#include <cstring>
#include <utility>

IString::IString(size_t size, char ch) : sz(size) {
    if (sz > 0) {
        data = new char[sz + 1];
        std::memset(data, ch, sz);
        data[sz] = '\0';
    }
}

IString::IString(const char* c_str) {
    if (c_str && c_str[0] != '\0') {
        sz = std::strlen(c_str);
        data = new char[sz + 1];
        std::memcpy(data, c_str, sz + 1);
    }
}

IString::IString(const IString& other) : sz(other.sz) {
    if (sz > 0 && other.data) {
        data = new char[sz + 1];
        std::memcpy(data, other.data, sz + 1);
    }
}

IString::IString(IString&& other) noexcept : data(other.data), sz(other.sz) {
    other.data = nullptr;
    other.sz = 0;
}

IString::~IString() noexcept {
    delete[] data;
}

void IString::swap(IString& other) noexcept {
    std::swap(sz, other.sz);
    std::swap(data, other.data);
}

IString& IString::operator=(const IString& other) {
    if (this != &other) {
        IString temp(other);
        swap(temp);
    }
    return *this;
}

IString& IString::operator=(IString&& other) noexcept {
    if (this != &other) {
        delete[] data;
        data = other.data;
        sz = other.sz;
        other.data = nullptr;
        other.sz = 0;
    }
    return *this;
}

void IString::append(const IString& other) {
    *this += other;
}

IString IString::substr(size_t start, size_t count) const {
    if (start >= sz || count == 0 || !data) return IString();

    size_t actual_count = std::min(count, sz - start);
    IString result;
    result.sz = actual_count;
    result.data = new char[actual_count + 1];
    std::memcpy(result.data, data + start, actual_count);
    result.data[actual_count] = '\0';

    return result;
}

IString& IString::operator+=(const IString& other) {
    if (other.sz == 0) return *this;

    size_t new_sz = sz + other.sz;
    char* new_data = new char[new_sz + 1];

    if (data && sz > 0) {
        std::memcpy(new_data, data, sz);
    }
    if (other.data && other.sz > 0) {
        std::memcpy(new_data + sz, other.data, other.sz);
    }
    new_data[new_sz] = '\0';

    delete[] data;
    data = new_data;
    sz = new_sz;

    return *this;
}

IString IString::operator+(const IString& other) const {
    IString result(*this);
    result += other;
    return result;
}

bool IString::operator==(const IString& other) const noexcept {
    if (sz != other.sz) return false;
    if (sz == 0) return true;
    return std::memcmp(data, other.data, sz) == 0;
}

bool IString::operator!=(const IString& other) const noexcept {
    return !(*this == other);
}

bool IString::operator<(const IString& other) const noexcept {
    return std::strcmp(c_str(), other.c_str()) < 0;
}

bool IString::operator>(const IString& other) const noexcept {
    return other < *this;
}

bool IString::operator<=(const IString& other) const noexcept {
    return !(other < *this);
}

bool IString::operator>=(const IString& other) const noexcept {
    return !(*this < other);
}

std::ostream& operator<<(std::ostream& os, const IString& str) {
    return os << str.c_str();
}

std::istream& operator>>(std::istream& is, IString& str) {
    char buffer[4096];
    if (is >> buffer) {
        str = IString(buffer);
    }
    return is;
}
