#pragma once
#include "SyntaxError.hpp"
#include "ParseNode.hpp"
#include "Token.hpp"
#include "Lexer.hpp"

class Parser {
public:
	Parser(Lexer& lexerRef, IVector<Token>& tokenLog, IVector<SyntaxError>& errorList);
	~Parser();

	Parser(const Parser&) = delete;
	Parser& operator=(const Parser&) = delete;

	ParseNode* parse();                

private:
	Lexer& lexer;
	IVector<Token>& tokenLog;
	IVector<SyntaxError>& errors;

	ParseNode* root = nullptr;
	size_type pos = 0;                 
	size_type lastErrorPos = 0;        
	size_type lastErrorIndex = 0;      
	bool hasLastError = false;
	size_type parenDepth = 0;          
	Token cur;                         
	Token nextTok;                     
	bool hasNext = false;
	bool eofSeen = false;
	Token eofToken;                   

	
	const Token& current() const;
	const Token& peekNext();           
	Token fetch();                     
	bool is(TokenType type) const { return current().type == type; }
	bool isTypeKeyword() const;
	bool isSyncToken() const;
	bool startsNumExpr() const;
	void advance();
	ParseNode* consumeTerminal();

	static IString describeToken(const Token& token);
	static IString positionText(const Token& token);        
	IString resumeText() const;                              
	void reportError(const IString& expected);
	void addRecoveryAt(size_type errorIndex, const IString& text);
	void addRecovery(const IString& text);                  
	void addToSkippedList(IString& list, size_type count) const;
	void closeSkippedList(IString& list, size_type count) const;
	void skipToSync(ParseNode* parent);
	void expectToken(TokenType type, const char* text, ParseNode* parent);
	void expectKeyword(TokenType type, const char* text, ParseNode* parent);

	ParseNode* parseBegin();
	ParseNode* parseEnd();
	ParseNode* parseDescriptions();
	ParseNode* parseDescr();
	ParseNode* parseVarList();
	ParseNode* parseOperators();
	ParseNode* parseOp();
	ParseNode* parseId(const char* expectedText);
	ParseNode* parseNumExpr();
	ParseNode* parseSimpleNumExpr();
	ParseNode* parseStringExpr();
	ParseNode* parseSimpleStringExpr();
};
