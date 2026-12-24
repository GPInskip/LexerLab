#include "ParseNode.hpp"

ParseNode* ParseNode::nonTerminal(const char* name) {
	ParseNode* node = new ParseNode(Kind::NONTERMINAL);
	node->name_ = name;
	return node;
}

ParseNode* ParseNode::terminal(const Token& token) {
	ParseNode* node = new ParseNode(Kind::TERMINAL);
	node->name_ = tokenTypeToString(token.type);
	node->lexeme_ = token.lexeme;
	node->line_ = token.line;
	node->column_ = token.column;
	return node;
}

ParseNode* ParseNode::missing(const IString& expected, size_type line, size_type column) {
	ParseNode* node = new ParseNode(Kind::MISSING);
	node->name_ = "ОШИБКА";
	node->lexeme_ = expected;
	node->line_ = line;
	node->column_ = column;
	return node;
}

ParseNode* ParseNode::skipped(const IString& description, size_type line, size_type column) {
	ParseNode* node = new ParseNode(Kind::SKIPPED);
	node->name_ = "ПРОПУЩЕНО";
	node->lexeme_ = description;
	node->line_ = line;
	node->column_ = column;
	return node;
}

ParseNode::~ParseNode() {
	for (size_type i = 0; i < children_.size(); ++i) {
		delete children_[i];
	}
}

void ParseNode::addChild(ParseNode* child) {
	if (child != nullptr) {
		children_.push_back(child);
	}
}

void ParseNode::print(std::ostream& os, const IString& prefix, bool isLast, bool isRoot) const {
	if (!isRoot) {

		const char* branch = isLast ? "\xE2\x94\x94\xE2\x94\x80\xE2\x94\x80 "
		                            : "\xE2\x94\x9C\xE2\x94\x80\xE2\x94\x80 ";
		os << prefix << branch;
	}

	switch (kind_) {
	case Kind::NONTERMINAL:
		os << name_;
		break;
	case Kind::TERMINAL:
		os << name_ << ": " << lexeme_ << " [" << line_ << ":" << column_ << "]";
		break;
	case Kind::MISSING:
		os << "<ОШИБКА: ожидалось " << lexeme_ << "> [" << line_ << ":" << column_ << "]";
		break;
	case Kind::SKIPPED:
		os << "<ПРОПУЩЕНО: " << lexeme_ << "> [" << line_ << ":" << column_ << "]";
		break;
	}
	os << "\n";

	IString childPrefix;
	if (!isRoot) {
		childPrefix = prefix + (isLast ? IString("    ") : IString("\xE2\x94\x82   "));   // "│   "
	}
	for (size_type i = 0; i < children_.size(); ++i) {
		children_[i]->print(os, childPrefix, i + 1 == children_.size(), false);
	}
}
