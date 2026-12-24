#include "PostfixGenerator.hpp"
#include "StringUtils.hpp"
#include "TreeUtils.hpp"

void PostfixGenerator::addToken(IString& line, const IString& token) {
	if (line.length() > 0) {
		line += " ";
	}
	line += token;
}

void PostfixGenerator::generate() {
	if (generated) {
		return;
	}
	generated = true;
	if (!isNonTerminal(tree, "Program") || tree->childCount() < 4) {
		return;
	}

	const ParseNode* beginName = leafOf(tree->child(0)->childCount() > 1 ? tree->child(0)->child(1) : nullptr);
	if (beginName != nullptr) {
		IString line;
		addToken(line, beginName->lexeme());
		addToken(line, "PROGRAM");
		lines.push_back(line);
	}

	emitDescriptions(tree->child(1));
	emitOperators(tree->child(2));


	const ParseNode* endName = leafOf(tree->child(3)->childCount() > 1 ? tree->child(3)->child(1) : nullptr);
	if (endName != nullptr) {
		IString line;
		addToken(line, endName->lexeme());
		addToken(line, "END");
		lines.push_back(line);
	}
}
void PostfixGenerator::emitDescriptions(const ParseNode* node) {
	const ParseNode* current = node;
	while (isNonTerminal(current, "Descriptions") && current->childCount() > 0) {
		const ParseNode* descr = current->child(0);
		if (isNonTerminal(descr, "Descr") && descr->childCount() >= 2) {
			const ParseNode* typeLeaf = leafOf(descr->child(0));
			IString line;
			size_type count = 0;

			const ParseNode* list = descr->child(1);                 
			while (isNonTerminal(list, "VarList") && list->childCount() > 0) {
				const ParseNode* nameLeaf = leafOf(list->child(0));
				if (nameLeaf != nullptr) {
					addToken(line, nameLeaf->lexeme());
					++count;
				}
				list = list->childCount() > 2 ? list->child(2) : nullptr;
			}
			addToken(line, numberToString(count));
			if (typeLeaf != nullptr) {
				addToken(line, typeLeaf->lexeme());
			}
			lines.push_back(line);
		}
		current = current->childCount() > 1 ? current->child(1) : nullptr;
	}
}


void PostfixGenerator::emitOperators(const ParseNode* node) {
	const ParseNode* current = node;
	while (isNonTerminal(current, "Operators") && current->childCount() > 0) {
		const ParseNode* op = current->child(0);
		if (isNonTerminal(op, "Op") && op->childCount() >= 3) {
			const ParseNode* nameLeaf = leafOf(op->child(0));
			const ParseNode* expr = op->child(2);
			if (nameLeaf != nullptr) {
				IString line;
				addToken(line, nameLeaf->lexeme());
				if (isNonTerminal(expr, "NumExpr")) {
					emitNumExpr(line, expr);
				}
				else if (isNonTerminal(expr, "StringExpr")) {
					emitStringExpr(line, expr);
				}
				addToken(line, "=");
				lines.push_back(line);
			}
		}
		current = current->childCount() > 1 ? current->child(1) : nullptr;
	}
}


void PostfixGenerator::emitNumExpr(IString& line, const ParseNode* node) {
	if (!isNonTerminal(node, "NumExpr") || node->childCount() == 0) {
		return;
	}
	emitSimpleNumExpr(line, node->child(0));

	const ParseNode* current = node;
	while (current->childCount() >= 3) {
		const ParseNode* opLeaf = current->child(1);
		const ParseNode* next = current->child(2);
		if (!isNonTerminal(next, "NumExpr") || next->childCount() == 0) {
			break;
		}
		emitSimpleNumExpr(line, next->child(0));
		addToken(line, opLeaf->lexeme());                
		current = next;
	}
}

void PostfixGenerator::emitSimpleNumExpr(IString& line, const ParseNode* node) {
	if (!isNonTerminal(node, "SimpleNumExpr") || node->childCount() == 0) {
		return;
	}
	const ParseNode* first = node->child(0);
	if (isNonTerminal(first, "Id") || isNonTerminal(first, "Const")) {
		const ParseNode* leaf = leafOf(first);
		if (leaf != nullptr) {
			addToken(line, leaf->lexeme());
		}
	}
	else if (first->kind() == ParseNode::Kind::TERMINAL && node->childCount() >= 2) {
		emitNumExpr(line, node->child(1));               
	}
}

void PostfixGenerator::emitStringExpr(IString& line, const ParseNode* node) {
	if (!isNonTerminal(node, "StringExpr") || node->childCount() == 0) {
		return;
	}
	const ParseNode* first = leafOf(node->child(0));
	if (first != nullptr) {
		addToken(line, first->lexeme());
	}
	const ParseNode* current = node;
	while (current->childCount() >= 3) {
		const ParseNode* opLeaf = current->child(1);
		const ParseNode* next = current->child(2);
		if (!isNonTerminal(next, "StringExpr") || next->childCount() == 0) {
			break;
		}
		const ParseNode* operand = leafOf(next->child(0));
		if (operand != nullptr) {
			addToken(line, operand->lexeme());
		}
		addToken(line, opLeaf->lexeme());
		current = next;
	}
}
