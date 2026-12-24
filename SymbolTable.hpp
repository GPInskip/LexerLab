#pragma once
#include "include.hpp"
enum class ValueType { INTEGER, CHARACTER, UNDEFINED };

inline const char* valueTypeToString(ValueType type) {
	switch (type) {
	case ValueType::INTEGER:   return "INTEGER";
	case ValueType::CHARACTER: return "CHARACTER";
	default:                   return "?";
	}
}

struct Symbol {
	IString name;
	ValueType type = ValueType::UNDEFINED;
	size_type line = 0;      
	size_type column = 0;
};

class SymbolTable {
private:
	IVector<Symbol> symbols;

public:
	bool declare(const IString& name, ValueType type, size_type line, size_type column) {
		if (find(name) >= 0) {
			return false;
		}
		Symbol symbol;
		symbol.name = name;
		symbol.type = type;
		symbol.line = line;
		symbol.column = column;
		symbols.push_back(symbol);
		return true;
	}
	int find(const IString& name) const {
		for (size_type i = 0; i < symbols.size(); ++i) {
			if (symbols[i].name == name) {
				return static_cast<int>(i);
			}
		}
		return -1;
	}

	size_type size() const { return symbols.size(); }
	const Symbol& at(size_type i) const { return symbols[i]; }


};
