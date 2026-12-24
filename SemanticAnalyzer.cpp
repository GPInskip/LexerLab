#include "SemanticAnalyzer.hpp"
#include "StringUtils.hpp"
#include "TreeUtils.hpp"

SemanticAnalyzer::SemanticAnalyzer(const ParseNode* parseTree, IVector<SemanticError>& errorList)
	: tree(parseTree), errors(errorList) {
}

void SemanticAnalyzer::addError(size_type line, size_type column, const IString& message) {
	SemanticError error;
	error.line = line;
	error.column = column;
	error.message = message;
	errors.push_back(error);
}


void SemanticAnalyzer::analyze() {
	if (!isNonTerminal(tree, "Program") || tree->childCount() < 4) {
		return;                       
	}
	processDescriptions(tree->child(1));
	processOperators(tree->child(2));
	checkProgramName(tree);          
}


void SemanticAnalyzer::checkProgramName(const ParseNode* program) {
	const ParseNode* begin = program->child(0);
	const ParseNode* end = program->child(3);
	if (begin->childCount() < 2 || end->childCount() < 2) {
		return;
	}
	const ParseNode* startName = leafOf(begin->child(1));
	const ParseNode* endName = leafOf(end->child(1));
	if (startName == nullptr || endName == nullptr) {
		return;
	}
	if (!(startName->lexeme() == endName->lexeme())) {
		addError(endName->line(), endName->column(),
			IString("Имя после END ('") + endName->lexeme() +
			"') не совпадает с именем программы после PROGRAM ('" + startName->lexeme() + "')");
	}
}


void SemanticAnalyzer::processDescriptions(const ParseNode* node) {
	const ParseNode* current = node;
	while (isNonTerminal(current, "Descriptions") && current->childCount() > 0) {
		processDescr(current->child(0));
		current = current->childCount() > 1 ? current->child(1) : nullptr;
	}
}

void SemanticAnalyzer::processDescr(const ParseNode* descr) {
	if (!isNonTerminal(descr, "Descr") || descr->childCount() < 2) {
		return;
	}
	const ParseNode* typeLeaf = leafOf(descr->child(0));
	if (typeLeaf == nullptr) {
		return;
	}
	ValueType type = (typeLeaf->lexeme() == "INTEGER") ? ValueType::INTEGER : ValueType::CHARACTER;

	
	const ParseNode* list = descr->child(1);
	while (isNonTerminal(list, "VarList") && list->childCount() > 0) {
		const ParseNode* nameLeaf = leafOf(list->child(0));
		if (nameLeaf != nullptr) {
			if (!table.declare(nameLeaf->lexeme(), type, nameLeaf->line(), nameLeaf->column())) {
				const Symbol& old = table.at(static_cast<size_type>(table.find(nameLeaf->lexeme())));
				addError(nameLeaf->line(), nameLeaf->column(),
					IString("Повторное объявление переменной '") + nameLeaf->lexeme() +
					"' (первое объявление: строка " + numberToString(old.line) +
					", позиция " + numberToString(old.column) + ")");
			}
		}
		list = list->childCount() > 2 ? list->child(2) : nullptr;
	}
}


void SemanticAnalyzer::processOperators(const ParseNode* node) {
	const ParseNode* current = node;
	while (isNonTerminal(current, "Operators") && current->childCount() > 0) {
		processOp(current->child(0));
		current = current->childCount() > 1 ? current->child(1) : nullptr;
	}
}


void SemanticAnalyzer::processOp(const ParseNode* op) {
	if (!isNonTerminal(op, "Op") || op->childCount() < 3) {
		return;
	}
	const ParseNode* assign = op->child(1);          
	const ParseNode* expr = op->child(2);


	ValueType left = lookupId(op->child(0));

	ValueType right = ValueType::UNDEFINED;
	if (isNonTerminal(expr, "StringExpr")) {
		right = ValueType::CHARACTER;                
	}
	else if (isNonTerminal(expr, "NumExpr")) {
		right = evalNumExpr(expr);
	}
	if (left != ValueType::UNDEFINED && right != ValueType::UNDEFINED && left != right) {
		const ParseNode* nameLeaf = leafOf(op->child(0)->childCount() > 0 ? op->child(0) : nullptr);
		IString name = nameLeaf != nullptr ? nameLeaf->lexeme() : IString("?");
		addError(assign->line(), assign->column(),
			IString("Несовместимые типы в присваивании: переменная '") + name + "' имеет тип " +
			valueTypeToString(left) + ", а выражение имеет тип " + valueTypeToString(right) +
			" (неявные преобразования типов не допускаются)");
	}
}

ValueType SemanticAnalyzer::lookupId(const ParseNode* idNode) {
	const ParseNode* leaf = leafOf(idNode);
	if (leaf == nullptr) {
		return ValueType::UNDEFINED;
	}
	int index = table.find(leaf->lexeme());
	if (index < 0) {
		addError(leaf->line(), leaf->column(),
			IString("Переменная '") + leaf->lexeme() + "' не объявлена");
		return ValueType::UNDEFINED;
	}
	return table.at(static_cast<size_type>(index)).type;
}

ValueType SemanticAnalyzer::evalNumExpr(const ParseNode* node) {
	if (!isNonTerminal(node, "NumExpr") || node->childCount() == 0) {
		return ValueType::UNDEFINED;
	}
	ValueType accumulated = evalSimpleNumExpr(node->child(0));

	const ParseNode* current = node;
	while (current->childCount() >= 3) {
		const ParseNode* opLeaf = current->child(1);
		const ParseNode* next = current->child(2);
		if (!isNonTerminal(next, "NumExpr") || next->childCount() == 0) {
			break;
		}
		ValueType right = evalSimpleNumExpr(next->child(0));    

		if (accumulated == ValueType::UNDEFINED || right == ValueType::UNDEFINED) {
			accumulated = ValueType::UNDEFINED;
		}
		else if (accumulated != ValueType::INTEGER || right != ValueType::INTEGER) {
			addError(opLeaf->line(), opLeaf->column(),
				IString("Операция '") + opLeaf->lexeme() +
				"' определена только для INTEGER, а операнды имеют типы " +
				valueTypeToString(accumulated) + " и " + valueTypeToString(right));
			accumulated = ValueType::UNDEFINED;
		}
		else {
			accumulated = ValueType::INTEGER;
		}
		current = next;
	}
	return accumulated;
}

ValueType SemanticAnalyzer::evalSimpleNumExpr(const ParseNode* node) {
	if (!isNonTerminal(node, "SimpleNumExpr") || node->childCount() == 0) {
		return ValueType::UNDEFINED;
	}
	const ParseNode* first = node->child(0);
	if (isNonTerminal(first, "Id")) {
		return lookupId(first);
	}
	if (isNonTerminal(first, "Const")) {
		return ValueType::INTEGER;
	}
	if (first->kind() == ParseNode::Kind::TERMINAL && node->childCount() >= 2) {
		return evalNumExpr(node->child(1));          
	}
	return ValueType::UNDEFINED;
}
