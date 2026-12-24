#pragma once
#include "ParseNode.hpp"
#include "SemanticError.hpp"
#include "SymbolTable.hpp"

class SemanticAnalyzer {
public:
	SemanticAnalyzer(const ParseNode* parseTree, IVector<SemanticError>& errorList);

	SemanticAnalyzer(const SemanticAnalyzer&) = delete;
	SemanticAnalyzer& operator=(const SemanticAnalyzer&) = delete;

	void analyze();
	const SymbolTable& symbols() const { return table; }

private:
	const ParseNode* tree;
	IVector<SemanticError>& errors;
	SymbolTable table;

	void addError(size_type line, size_type column, const IString& message);

	void checkProgramName(const ParseNode* program);
	void processDescriptions(const ParseNode* node);
	void processDescr(const ParseNode* descr);
	void processOperators(const ParseNode* node);
	void processOp(const ParseNode* op);

	ValueType lookupId(const ParseNode* idNode);                 
	ValueType evalNumExpr(const ParseNode* node);
	ValueType evalSimpleNumExpr(const ParseNode* node);
};
