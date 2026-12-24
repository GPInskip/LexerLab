#pragma once
#include "ParseNode.hpp"

class PostfixGenerator {
public:
	explicit PostfixGenerator(const ParseNode* parseTree) : tree(parseTree) {}

	PostfixGenerator(const PostfixGenerator&) = delete;
	PostfixGenerator& operator=(const PostfixGenerator&) = delete;

	void generate();                                   
	size_type lineCount() const { return lines.size(); }
	const IString& line(size_type i) const { return lines[i]; }

private:
	const ParseNode* tree;
	IVector<IString> lines;
	bool generated = false;

	static void addToken(IString& line, const IString& token);
	void emitDescriptions(const ParseNode* node);
	void emitOperators(const ParseNode* node);
	void emitNumExpr(IString& line, const ParseNode* node);
	void emitSimpleNumExpr(IString& line, const ParseNode* node);
	void emitStringExpr(IString& line, const ParseNode* node);
};
