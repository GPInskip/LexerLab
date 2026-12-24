#pragma once
#include "Token.hpp"

class ParseNode {
public:
	enum class Kind { NONTERMINAL, TERMINAL, MISSING, SKIPPED };

	static ParseNode* nonTerminal(const char* name);
	static ParseNode* terminal(const Token& token);
	static ParseNode* missing(const IString& expected, size_type line, size_type column);   
	static ParseNode* skipped(const IString& description, size_type line, size_type column);

	~ParseNode();                                 
	ParseNode(const ParseNode&) = delete;
	ParseNode& operator=(const ParseNode&) = delete;

	void addChild(ParseNode* child);              

	Kind kind() const { return kind_; }
	const IString& name() const { return name_; }
	size_type childCount() const { return children_.size(); }
	const ParseNode* child(size_type i) const { return children_[i]; }
	const IString& lexeme() const { return lexeme_; }  
	size_type line() const { return line_; }
	size_type column() const { return column_; }

	void print(std::ostream& os) const { print(os, IString(), true, true); }

private:
	explicit ParseNode(Kind kind) : kind_(kind) {}
	void print(std::ostream& os, const IString& prefix, bool isLast, bool isRoot) const;

	Kind kind_;
	IString name_;         
	IString lexeme_;        
	size_type line_ = 0;
	size_type column_ = 0;
	IVector<ParseNode*> children_;
};
