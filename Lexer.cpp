#include "Lexer.hpp"

Lexer::Lexer(const char* filename, HashTable& table, IVector<LexError>& errorList)
	: file(filename), hashTable(table), errors(errorList) {
}

Lexer::~Lexer() {
	if (file.is_open()) {
		file.close();
	}
}

int Lexer::peekChar() {
	return file.peek();
}

char Lexer::getChar() {
	char symbol = static_cast<char>(file.get());
	if (symbol == '\n') {
		currentLine++;
		currentColumn = 1;
	}
	else {
		currentColumn++;
	}
	return symbol;
}

bool Lexer::isAlpha(int ch) const noexcept {
	return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z');
}

bool Lexer::isDigit(int ch) const noexcept {
	return (ch >= '0' && ch <= '9');
}

bool Lexer::isSpace(int ch) const noexcept {
	return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f';
}

bool Lexer::isOperator(int ch) const noexcept {
	return ch == '+' || ch == '-' || ch == '=';
}

bool Lexer::isDelimiter(int ch) const noexcept {
	return ch == ',' || ch == '(' || ch == ')';
}

bool Lexer::isSeparator(int ch) const noexcept {
	return ch == EOF || isSpace(ch) || isOperator(ch) || isDelimiter(ch);
}

TokenType Lexer::checkKeyword(const IString& word) const {
	if (word == "PROGRAM") { return TokenType::KW_PROGRAM; }
	if (word == "END") { return TokenType::KW_END; }
	if (word == "INTEGER") { return TokenType::KW_INTEGER; }
	if (word == "CHARACTER") { return TokenType::KW_CHARACTER; }
	return TokenType::IDENTIFIER;
}

TokenType Lexer::getOperatorOrDelimiterTokenType(int ch) const noexcept {
	switch (ch) {
	case '=': return TokenType::OP_ASSIGN;
	case '+': return TokenType::OP_PLUS;
	case '-': return TokenType::OP_MINUS;
	case ',': return TokenType::DELIMITER_COMMA;
	case '(': return TokenType::DELIMITER_LPAREN;
	case ')': return TokenType::DELIMITER_RPAREN;
	default:  return TokenType::UNKNOWN;
	}
}

void Lexer::addError(size_type line, size_type column, const IString& fragment, const IString& message) {
	LexError error;
	error.line = line;
	error.column = column;
	error.fragment = fragment;
	error.message = message;
	errors.push_back(error);
}

Token Lexer::makeToken(TokenType type, const IString& lexeme, size_type line, size_type column) {
	Token token;
	token.type = type;
	token.lexeme = lexeme;
	token.line = line;
	token.column = column;
	if (hashTable.push(token) < 0) {
		addError(line, column, lexeme, "Хеш-таблица заполнена: лексема не занесена в таблицу");
	}
	return token;
}

Token Lexer::getNextToken() {
	State state = State::START;
	IString buffer;
	IString errorMessage;
	size_type startLine = currentLine;
	size_type startColumn = currentColumn;
	bool badString = false;

	while (true) {

		int ch = peekChar();   

		switch (state)
		{
		case Lexer::State::START:

			if (ch == EOF) {
				Token eof;
				eof.type = TokenType::END_OF_FILE;
				eof.lexeme = IString("END_OF_FILE");
				eof.line = currentLine;
				eof.column = currentColumn;
				return eof;
			}
			if (isSpace(ch)) {
				getChar();
				break;
			}

			startLine = currentLine;
			startColumn = currentColumn;

			if (isAlpha(ch)) {
				buffer += IString(1, getChar());
				state = State::IN_WORD;
			}
			else if (isDigit(ch)) {
				buffer += IString(1, getChar());
				state = State::IN_INTEGER;
			}
			else if (ch == '\'') {
				buffer += IString(1, getChar());
				badString = false;
				state = State::IN_STRING;
			}
			else if (isOperator(ch) || isDelimiter(ch)) {
				char op = getChar();
				return makeToken(getOperatorOrDelimiterTokenType(op), IString(1, op), startLine, startColumn);
			}
			else {
				errorMessage = "Недопустимый символ";
				state = State::IN_ERROR;   
			}
			break;

		case Lexer::State::IN_WORD:

			if (isAlpha(ch)) {
				buffer += IString(1, getChar());
			}
			else if (isSeparator(ch)) {
				return makeToken(checkKeyword(buffer), buffer, startLine, startColumn);
			}
			else {
				errorMessage = "Недопустимый символ в идентификаторе (допустимы только латинские буквы)";
				state = State::IN_ERROR;
			}
			break;

		case Lexer::State::IN_INTEGER:

			if (isDigit(ch)) {
				if (buffer.length() == 1 && buffer[0] == '0') {
					errorMessage = "	Число не может начинаться с нуля";
					state = State::IN_ERROR;
				}
				else {
					buffer += IString(1, getChar());
				}
			}
			else if (isSeparator(ch)) {
				return makeToken(TokenType::INTEGER_CONSTANT, buffer, startLine, startColumn);
			}
			else {
				errorMessage = "Недопустимый символ в целой константе";
				state = State::IN_ERROR;
			}
			break;

		case Lexer::State::IN_STRING:

			if (ch == '\'') {
				buffer += IString(1, getChar());
				if (badString) {
					addError(startLine, startColumn, buffer, "Недопустимый символ в строковой константе (допустимы только латинские буквы и цифры)");
				}
				else if (buffer.length() == 2) {
					addError(startLine, startColumn, buffer, "Пустая строковая константа");
				}
				else {
					return makeToken(TokenType::STRING_CONSTANT, buffer, startLine, startColumn);
				}
				buffer = IString();
				state = State::START;
			}
			else if (ch == EOF || ch == '\n' || ch == '\r') {   // перевод строки не съедаем
				addError(startLine, startColumn, buffer, "Не закрыта строковая константа (нет закрывающей кавычки)");
				buffer = IString();
				state = State::START;
			}
			else {
				if (!isAlpha(ch) && !isDigit(ch)) {
					badString = true;
				}
				buffer += IString(1, getChar());
			}
			break;

		case Lexer::State::IN_ERROR:
			if (!isSeparator(ch)) {
				buffer += IString(1, getChar());
			}
			else {
				addError(startLine, startColumn, buffer, errorMessage);
				buffer = IString();
				errorMessage = IString();
				state = State::START;
			}
			break;

		}
	}
}
