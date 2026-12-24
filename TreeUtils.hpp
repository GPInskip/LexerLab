#pragma once
#include "ParseNode.hpp"
inline bool isNonTerminal(const ParseNode* node, const char* name) {
	return node != nullptr && node->kind() == ParseNode::Kind::NONTERMINAL && node->name() == name;
}

inline const ParseNode* leafOf(const ParseNode* node) {
	if (node != nullptr && node->childCount() > 0 && node->child(0)->kind() == ParseNode::Kind::TERMINAL) {
		return node->child(0);
	}
	return nullptr;
}
