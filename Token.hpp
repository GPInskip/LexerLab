#pragma once
#include "include.hpp"


enum class TokenType {
	// клюевые слова
	KW_PROGRAM,
	KW_END,
	KW_INTEGER,
	KW_CHARACTER,

	// константы и индентификаторы
	IDENTIFIER,
	INTEGER_CONSTANT,
	STRING_CONSTANT,

	// операторы
	OP_ASSIGN,
	OP_PLUS,
	OP_MINUS,

	// сепаратары
	DELIMITER_COMMA,
	DELIMITER_LPAREN,
	DELIMITER_RPAREN,

	// другое
	UNKNOWN,
	END_OF_FILE
};

struct Token
{
	TokenType type = TokenType::UNKNOWN;
	IString lexeme;
	size_type line = 0;
	size_type column = 0;
	int hashIndex = -1;      
};

inline const char* tokenTypeToString(TokenType type) {
	switch (type) {
	case TokenType::KW_PROGRAM:
	case TokenType::KW_END:
	case TokenType::KW_INTEGER:
	case TokenType::KW_CHARACTER:
		return "KEYWORD";

	case TokenType::IDENTIFIER:
		return "IDENTIFIER";

	case TokenType::INTEGER_CONSTANT:
		return "INT_CONST";

	case TokenType::STRING_CONSTANT:
		return "STRING_CONST";

	case TokenType::OP_ASSIGN:
	case TokenType::OP_PLUS:
	case TokenType::OP_MINUS:
		return "OPERATOR";

	case TokenType::DELIMITER_COMMA:
	case TokenType::DELIMITER_LPAREN:
	case TokenType::DELIMITER_RPAREN:
		return "DELIMITER";

	case TokenType::END_OF_FILE:
		return "EOF";

	default:
		return "UNKNOWN";
	}
}
