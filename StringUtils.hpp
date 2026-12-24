#pragma once
#include "include.hpp"

inline IString numberToString(size_type value) {
	if (value == 0) {
		return IString("0");
	}
	char digits[24];
	int count = 0;
	while (value > 0) {
		digits[count++] = static_cast<char>('0' + value % 10);
		value /= 10;
	}
	IString result;
	while (count > 0) {
		result += IString(1, digits[--count]);
	}
	return result;
}
