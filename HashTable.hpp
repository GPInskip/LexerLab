#pragma once
#include "Token.hpp"

struct HashEntry {
	TokenType type = TokenType::UNKNOWN;
	IString lexeme;
	size_type index = 0;
	bool is_occupied = false;
};

inline size_type hashFunction(const IString& lexeme, size_type table_size) {
	size_type hash_number = 0;
	for (size_type i = 0; i < lexeme.length(); ++i) {
		hash_number = (hash_number * 31 % table_size + static_cast<unsigned char>(lexeme[i])) % table_size;
	}
	return hash_number;
}


class HashTable {
private:
	size_type size;
	size_type count = 0;
	IVector<HashEntry> hashTable;

public:
	explicit HashTable(size_type tableSize = 1031) : size(tableSize < 1 ? 1 : tableSize), hashTable(size) {}
	~HashTable() {}

	HashTable(const HashTable&) = delete;
	HashTable& operator=(const HashTable&) = delete;

	size_type capacity() const { return size; }
	size_type used() const { return count; }

	
	int push(Token& token) {
		const size_type start = hashFunction(token.lexeme, size);
		size_type index = start;

		do {
			HashEntry& entry = hashTable[index];

			if (!entry.is_occupied) {
				entry.type = token.type;
				entry.lexeme = token.lexeme;
				entry.index = index;
				entry.is_occupied = true;
				++count;
				token.hashIndex = static_cast<int>(index);
				return 0;
			}
			if (entry.type == token.type && entry.lexeme == token.lexeme) {
				token.hashIndex = static_cast<int>(index);
				return 1;
			}
			index = (index + 1) % size;
		} while (index != start);

		token.hashIndex = -1;
		return -1;
	}

	void printToFile(std::ostream& os) const {
		os << "Тип лексемы | Лексема | Индекс в хеш-таблице\n";
		for (size_type i = 0; i < size; ++i) {
			if (hashTable[i].is_occupied) {
				os << tokenTypeToString(hashTable[i].type) << " | "
					<< hashTable[i].lexeme << " | "
					<< hashTable[i].index << "\n";
			}
		}
	}
};
