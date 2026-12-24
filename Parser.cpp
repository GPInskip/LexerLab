#include "Parser.hpp"
#include "StringUtils.hpp"

static const size_type MAX_PAREN_DEPTH = 200;     
static const size_type MAX_LISTED_TOKENS = 8;


Parser::Parser(Lexer& lexerRef, IVector<Token>& log, IVector<SyntaxError>& errorList)
	: lexer(lexerRef), tokenLog(log), errors(errorList) {
}

Parser::~Parser() {
	delete root;
}

Token Parser::fetch() {
	if (eofSeen) {
		return eofToken;
	}
	Token token = lexer.getNextToken();
	tokenLog.push_back(token);               
	if (token.type == TokenType::END_OF_FILE) {
		eofSeen = true;
		eofToken = token;
	}
	return token;
}

const Token& Parser::current() const {
	return cur;
}

const Token& Parser::peekNext() {
	if (cur.type == TokenType::END_OF_FILE) {
		return cur;
	}
	if (!hasNext) {
		nextTok = fetch();
		hasNext = true;
	}
	return nextTok;
}

bool Parser::isTypeKeyword() const {
	return is(TokenType::KW_INTEGER) || is(TokenType::KW_CHARACTER);
}


bool Parser::isSyncToken() const {
	return is(TokenType::IDENTIFIER) || isTypeKeyword() ||
	       is(TokenType::KW_END) || is(TokenType::END_OF_FILE);
}

bool Parser::startsNumExpr() const {
	return is(TokenType::IDENTIFIER) || is(TokenType::INTEGER_CONSTANT) || is(TokenType::DELIMITER_LPAREN);
}

void Parser::advance() {
	if (is(TokenType::END_OF_FILE)) {       
		return;
	}
	++pos;
	if (hasNext) {
		cur = nextTok;
		hasNext = false;
	}
	else {
		cur = fetch();                     
	}
}

ParseNode* Parser::consumeTerminal() {
	ParseNode* node = ParseNode::terminal(current());
	advance();
	return node;
}

IString Parser::describeToken(const Token& token) {
	IString result;
	switch (token.type) {
	case TokenType::KW_PROGRAM:
	case TokenType::KW_END:
	case TokenType::KW_INTEGER:
	case TokenType::KW_CHARACTER:
		result = "ключевое слово '"; result += token.lexeme; result += "'"; break;
	case TokenType::IDENTIFIER:
		result = "идентификатор '"; result += token.lexeme; result += "'"; break;
	case TokenType::INTEGER_CONSTANT:
		result = "целая константа "; result += token.lexeme; break;
	case TokenType::STRING_CONSTANT:
		result = "строковая константа "; result += token.lexeme; break;   
	case TokenType::OP_ASSIGN:
	case TokenType::OP_PLUS:
	case TokenType::OP_MINUS:
		result = "оператор '"; result += token.lexeme; result += "'"; break;
	case TokenType::DELIMITER_COMMA:
	case TokenType::DELIMITER_LPAREN:
	case TokenType::DELIMITER_RPAREN:
		result = "разделитель '"; result += token.lexeme; result += "'"; break;
	case TokenType::END_OF_FILE:
		result = "конец файла"; break;
	default:
		result = "неизвестный токен"; break;
	}
	return result;
}

IString Parser::positionText(const Token& token) {
	return IString("[") + numberToString(token.line) + ":" + numberToString(token.column) + "]";
}

IString Parser::resumeText() const {
	return IString("разбор продолжен с токена: ") + describeToken(current()) + " " + positionText(current());
}


void Parser::reportError(const IString& expected) {
	if (hasLastError && lastErrorPos == pos) {
		return;
	}
	hasLastError = true;
	lastErrorPos = pos;

	const Token& token = current();
	SyntaxError error;
	error.line = token.line;
	error.column = token.column;
	error.expected = expected;
	error.found = describeToken(token);
	error.message = IString("Ожидалось: ") + expected + "; найдено: " + error.found;
	errors.push_back(error);
	lastErrorIndex = errors.size() - 1;
}

void Parser::addRecoveryAt(size_type errorIndex, const IString& text) {
	if (errorIndex >= errors.size()) {
		return;
	}
	if (errors[errorIndex].recovery.length() > 0) {
		errors[errorIndex].recovery += "; ";
	}
	errors[errorIndex].recovery += text;
}

void Parser::addRecovery(const IString& text) {
	if (hasLastError) {
		addRecoveryAt(lastErrorIndex, text);
	}
}


void Parser::addToSkippedList(IString& list, size_type count) const {
	if (count >= MAX_LISTED_TOKENS) {
		return;
	}
	if (count > 0) {
		list += ", ";
	}
	list += current().lexeme;
	list += " ";
	list += positionText(current());
}

void Parser::closeSkippedList(IString& list, size_type count) const {
	if (count > MAX_LISTED_TOKENS) {
		list += " ... и ещё ";
		list += numberToString(count - MAX_LISTED_TOKENS);
		list += " токен(ов)";
	}
}

void Parser::skipToSync(ParseNode* parent) {
	const size_type firstLine = current().line;
	const size_type firstColumn = current().column;
	IString list;
	size_type count = 0;

	while (!isSyncToken()) {
		addToSkippedList(list, count);
		++count;
		advance();
	}
	if (count == 0) {
		return;
	}
	closeSkippedList(list, count);
	if (parent != nullptr) {
		parent->addChild(ParseNode::skipped(list, firstLine, firstColumn));
	}
	addRecovery(IString("пропущены токены: ") + list + "; " + resumeText());
}

void Parser::expectToken(TokenType type, const char* text, ParseNode* parent) {
	if (is(type)) {
		parent->addChild(consumeTerminal());
		return;
	}
	reportError(text);
	parent->addChild(ParseNode::missing(text, current().line, current().column));
	addRecovery(IString("отсутствующий элемент (") + text + ") вставлен в разбор; " + resumeText());
}


void Parser::expectKeyword(TokenType type, const char* text, ParseNode* parent) {
	if (is(type)) {
		parent->addChild(consumeTerminal());
		return;
	}
	reportError(text);
	parent->addChild(ParseNode::missing(text, current().line, current().column));

	if (is(TokenType::IDENTIFIER) && peekNext().type == TokenType::IDENTIFIER) {
		IString skipped = current().lexeme + " " + positionText(current());
		parent->addChild(ParseNode::skipped(skipped, current().line, current().column));
		advance();
		addRecovery(IString("отсутствующий элемент (") + text + ") вставлен в разбор; токен " + skipped +
		            " пропущен (похоже на опечатку в ключевом слове); " + resumeText());
	}
	else {
		addRecovery(IString("отсутствующий элемент (") + text + ") вставлен в разбор; " + resumeText());
	}
}


ParseNode* Parser::parse() {
	delete root;
	root = nullptr;
	pos = 0;
	hasLastError = false;
	parenDepth = 0;
	eofSeen = false;
	hasNext = false;
	cur = fetch();                          

	root = ParseNode::nonTerminal("Program");
	root->addChild(parseBegin());
	root->addChild(parseDescriptions());
	root->addChild(parseOperators());
	root->addChild(parseEnd());

	if (!is(TokenType::END_OF_FILE)) {
		reportError("конец программы (после 'END Id' ничего быть не должно)");
		const size_type firstLine = current().line;
		const size_type firstColumn = current().column;
		IString list;
		size_type count = 0;
		while (!is(TokenType::END_OF_FILE)) {
			addToSkippedList(list, count);
			++count;
			advance();
		}
		closeSkippedList(list, count);
		root->addChild(ParseNode::skipped(list, firstLine, firstColumn));
		addRecovery(IString("пропущены все оставшиеся токены до конца файла: ") + list + "; разбор завершён");
	}
	return root;
}


ParseNode* Parser::parseBegin() {
	ParseNode* node = ParseNode::nonTerminal("Begin");
	expectKeyword(TokenType::KW_PROGRAM, "ключевое слово PROGRAM", node);
	node->addChild(parseId("идентификатор (имя программы после PROGRAM)"));
	return node;
}


ParseNode* Parser::parseEnd() {
	ParseNode* node = ParseNode::nonTerminal("End");
	expectKeyword(TokenType::KW_END, "ключевое слово END", node);
	node->addChild(parseId("идентификатор (имя программы после END)"));
	return node;
}

ParseNode* Parser::parseId(const char* expectedText) {
	ParseNode* node = ParseNode::nonTerminal("Id");
	expectToken(TokenType::IDENTIFIER, expectedText, node);
	return node;
}


ParseNode* Parser::parseDescriptions() {
	ParseNode* rootNode = ParseNode::nonTerminal("Descriptions");
	if (!isTypeKeyword()) {
		reportError("описание переменных (INTEGER или CHARACTER)");
		rootNode->addChild(ParseNode::missing("описание переменных (INTEGER или CHARACTER)",
		                                      current().line, current().column));
		addRecovery(IString("описание переменных пропущено (вставлено в разбор); ") + resumeText());
		return rootNode;
	}

	ParseNode* tail = rootNode;
	while (true) {
		tail->addChild(parseDescr());
		if (!isTypeKeyword()) {
			break;
		}
		ParseNode* next = ParseNode::nonTerminal("Descriptions");
		tail->addChild(next);
		tail = next;
	}
	return rootNode;
}
ParseNode* Parser::parseDescr() {
	ParseNode* node = ParseNode::nonTerminal("Descr");
	ParseNode* type = ParseNode::nonTerminal("Type");
	type->addChild(consumeTerminal());         
	node->addChild(type);
	node->addChild(parseVarList());
	return node;
}


ParseNode* Parser::parseVarList() {
	ParseNode* rootNode = ParseNode::nonTerminal("VarList");
	ParseNode* tail = rootNode;
	tail->addChild(parseId("идентификатор (имя переменной)"));

	while (is(TokenType::DELIMITER_COMMA)) {
		tail->addChild(consumeTerminal());
		ParseNode* next = ParseNode::nonTerminal("VarList");
		tail->addChild(next);
		tail = next;
		tail->addChild(parseId("идентификатор (имя переменной после запятой)"));
	}
	return rootNode;
}


ParseNode* Parser::parseOperators() {
	ParseNode* rootNode = ParseNode::nonTerminal("Operators");
	ParseNode* tail = rootNode;
	bool hasOp = false;

	while (true) {
		if (is(TokenType::IDENTIFIER)) {
			if (hasOp) {
				ParseNode* next = ParseNode::nonTerminal("Operators");
				tail->addChild(next);
				tail = next;
			}
			tail->addChild(parseOp());
			hasOp = true;
		}
		else if (isTypeKeyword()) {
			const size_type firstLine = current().line;
			const size_type firstColumn = current().column;
			reportError("оператор присваивания или END (описания переменных должны стоять перед операторами)");
			const bool hadError = hasLastError;
			const size_type errorIndex = lastErrorIndex;      
			delete parseDescr();
			tail->addChild(ParseNode::skipped("описание переменных (разобрано и отброшено)", firstLine, firstColumn));
			if (hadError) {
				addRecoveryAt(errorIndex, IString("описание переменных разобрано и отброшено, так как оно стоит после операторов; ") + resumeText());
			}
		}
		else if (is(TokenType::KW_END) || is(TokenType::END_OF_FILE)) {
			if (!hasOp) {
				reportError("оператор присваивания (Id = выражение), нужен хотя бы один");
				rootNode->addChild(ParseNode::missing("оператор присваивания (Id = выражение)",
				                                      current().line, current().column));
				addRecovery(IString("оператор присваивания пропущен (вставлен в разбор); ") + resumeText());
			}
			break;
		}
		else {
			
			reportError("оператор присваивания (Id = выражение) или END");
			skipToSync(tail);
		}
	}
	return rootNode;
}


ParseNode* Parser::parseOp() {
	ParseNode* node = ParseNode::nonTerminal("Op");
	node->addChild(parseId("идентификатор (левая часть присваивания)"));
	expectToken(TokenType::OP_ASSIGN, "знак '='", node);

	if (is(TokenType::STRING_CONSTANT)) {
		node->addChild(parseStringExpr());
	}
	else if (startsNumExpr()) {
		node->addChild(parseNumExpr());
	}
	else {
		reportError("выражение (идентификатор, целое число, '(' или строка в кавычках)");
		node->addChild(ParseNode::missing("выражение", current().line, current().column));
		addRecovery(IString("выражение пропущено (вставлено в разбор); ") + resumeText());
	}
	return node;
}


ParseNode* Parser::parseNumExpr() {
	ParseNode* rootNode = ParseNode::nonTerminal("NumExpr");
	ParseNode* tail = rootNode;

	while (true) {
		tail->addChild(parseSimpleNumExpr());
		if (!is(TokenType::OP_PLUS) && !is(TokenType::OP_MINUS)) {
			break;
		}
		tail->addChild(consumeTerminal());          
		ParseNode* next = ParseNode::nonTerminal("NumExpr");
		tail->addChild(next);
		tail = next;
	}
	return rootNode;
}


ParseNode* Parser::parseSimpleNumExpr() {
	ParseNode* node = ParseNode::nonTerminal("SimpleNumExpr");

	if (is(TokenType::IDENTIFIER)) {
		node->addChild(parseId("идентификатор"));
	}
	else if (is(TokenType::INTEGER_CONSTANT)) {
		ParseNode* constant = ParseNode::nonTerminal("Const");
		constant->addChild(consumeTerminal());
		node->addChild(constant);
	}
	else if (is(TokenType::DELIMITER_LPAREN)) {
		node->addChild(consumeTerminal());          
		if (parenDepth >= MAX_PAREN_DEPTH) {
			reportError("вложенность скобок не больше 200 уровней");
			node->addChild(ParseNode::missing("вложенность скобок не больше 200 уровней",
			                                  current().line, current().column));
			size_type level = 1;
			while (!is(TokenType::END_OF_FILE) && level > 0) {
				if (is(TokenType::DELIMITER_LPAREN)) ++level;
				else if (is(TokenType::DELIMITER_RPAREN)) --level;
				advance();
			}
			addRecovery(IString("выражение в скобках пропущено до парной ')'; ") + resumeText());
			return node;
		}
		++parenDepth;
		node->addChild(parseNumExpr());
		--parenDepth;
		expectToken(TokenType::DELIMITER_RPAREN, "закрывающая скобка ')'", node);
	}
	else {
		reportError("идентификатор, целое число или '('");
		node->addChild(ParseNode::missing("идентификатор, целое число или '('", current().line, current().column));
		addRecovery(IString("операнд пропущен (вставлен в разбор); ") + resumeText());
	}
	return node;
}

ParseNode* Parser::parseStringExpr() {
	ParseNode* rootNode = ParseNode::nonTerminal("StringExpr");
	ParseNode* tail = rootNode;

	while (true) {
		tail->addChild(parseSimpleStringExpr());
		if (!is(TokenType::OP_PLUS)) {
			break;
		}
		tail->addChild(consumeTerminal());          
		ParseNode* next = ParseNode::nonTerminal("StringExpr");
		tail->addChild(next);
		tail = next;
	}
	return rootNode;
}


ParseNode* Parser::parseSimpleStringExpr() {
	ParseNode* node = ParseNode::nonTerminal("SimpleStringExpr");
	expectToken(TokenType::STRING_CONSTANT, "строковая константа в одинарных кавычках", node);
	return node;
}
