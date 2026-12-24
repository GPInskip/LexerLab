#pragma once
#include <cstddef>
#include <iostream>

class IString {
private:
    char* data = nullptr;
    size_t sz = 0;

public:
    IString() noexcept = default;
    IString(size_t size, char ch);
    IString(const char* c_str);
    IString(const IString& other);
    IString(IString&& other) noexcept;

    ~IString() noexcept;

    IString& operator=(const IString& other);
    IString& operator=(IString&& other) noexcept;

    void swap(IString& other) noexcept;
    const char* c_str() const noexcept { return data ? data : ""; }
    size_t length() const noexcept { return sz; }
    bool empty() const noexcept { return sz == 0; }

    char& operator[](size_t index) noexcept { return data[index]; }
    const char& operator[](size_t index) const noexcept { return data[index]; }

    void append(const IString& other);
    IString substr(size_t start, size_t count) const;

    IString& operator+=(const IString& other);
    IString operator+(const IString& other) const;

    bool operator==(const IString& other) const noexcept;
    bool operator!=(const IString& other) const noexcept;
    bool operator<(const IString& other) const noexcept;
    bool operator>(const IString& other) const noexcept;
    bool operator<=(const IString& other) const noexcept;
    bool operator>=(const IString& other) const noexcept;

    friend std::ostream& operator<<(std::ostream& os, const IString& str);
    friend std::istream& operator>>(std::istream& is, IString& str);
};
