#pragma once
#include <fstream>
#include "LexError.hpp"
#include "HashTable.hpp"

class Lexer {
private:
	enum class State {
		START,
		IN_WORD,
		IN_INTEGER,
		IN_STRING,
		IN_ERROR
	};

	std::ifstream file;
	HashTable& hashTable;
	IVector<LexError>& errors;

	size_type currentLine = 1;
	size_type currentColumn = 1;

	int peekChar();
	char getChar();

	bool isAlpha(int ch) const noexcept;
	bool isDigit(int ch) const noexcept;
	bool isSpace(int ch) const noexcept;
	bool isSeparator(int ch) const noexcept;
	bool isOperator(int ch) const noexcept;
	bool isDelimiter(int ch) const noexcept;

	TokenType checkKeyword(const IString& word) const;
	TokenType getOperatorOrDelimiterTokenType(int ch) const noexcept;

	void addError(size_type line, size_type column, const IString& fragment, const IString& message);
	Token makeToken(TokenType type, const IString& lexeme, size_type line, size_type column);

public:
	Lexer(const char* filename, HashTable& table, IVector<LexError>& errorList);
	~Lexer();

	bool isOpen() const { return file.is_open(); }

	Token getNextToken();
};
