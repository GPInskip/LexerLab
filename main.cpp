#include <iostream>
#include <fstream>
#include "Lexer.hpp"
#include "Parser.hpp"
#include "SemanticAnalyzer.hpp"
#include "PostfixGenerator.hpp"

int main(int argc, char* argv[]) {
    const char* inPath = argc > 1 ? argv[1] : "input.txt";
    const char* outPath = argc > 2 ? argv[2] : "output.txt";


    HashTable hashTable;
    IVector<LexError> errors;
    IVector<Token> tokens;
    IVector<SyntaxError> syntaxErrors;

    Lexer lexer(inPath, hashTable, errors);
    if (!lexer.isOpen()) {
        std::cerr << "Error: Could not open " << inPath << "\n";
        return 1;
    }

    Parser parser(lexer, tokens, syntaxErrors);
    ParseNode* tree = parser.parse();

 
    const bool inputIsValid = (errors.size() == 0 && syntaxErrors.size() == 0);
    IVector<SemanticError> semanticErrors;
    SemanticAnalyzer semantic(tree, semanticErrors);
    PostfixGenerator postfix(tree);
    if (inputIsValid) {
        semantic.analyze();
        postfix.generate();
    }

    
    std::ofstream outFile(outPath);
    if (!outFile.is_open()) {
        std::cerr << "Error: Could not create " << outPath << "\n";
        return 1;
    }
    outFile << "\xEF\xBB\xBF";   

    outFile << "=== ХЕШ-ТАБЛИЦА ЛЕКСЕМ (занято " << hashTable.used() << " из " << hashTable.capacity() << ") ===\n";
    hashTable.printToFile(outFile);
    outFile << "\n";

    outFile << "=== ЛЕКСИЧЕСКИЕ ОШИБКИ (" << errors.size() << ") ===\n";
    if (errors.size() == 0) {
        outFile << "Ошибок не обнаружено.\n";
    }
    else {
        for (size_type i = 0; i < errors.size(); ++i) {
            outFile << "Лексическая ошибка | строка " << errors[i].line
                << ", позиция " << errors[i].column
                << " | " << errors[i].message
                << " (фрагмент: '" << errors[i].fragment << "')\n";
        }
    }
    outFile << "\n";

    outFile << "=== ПОСЛЕДОВАТЕЛЬНОСТЬ ТОКЕНОВ ===\n";
    for (size_type i = 0; i < tokens.size(); ++i) {
        outFile << "[" << tokens[i].line << ":" << tokens[i].column << "] "
            << tokenTypeToString(tokens[i].type) << " -> '"
            << tokens[i].lexeme << "' (индекс в хеш-таблице: ";
        if (tokens[i].hashIndex < 0) outFile << "-";
        else outFile << tokens[i].hashIndex;
        outFile << ")\n";
    }
    outFile << "\n";

    outFile << "=== СИНТАКСИЧЕСКИЕ ОШИБКИ (" << syntaxErrors.size() << ") ===\n";
    if (errors.size() > 0) {
        outFile << "Примечание: лексически ошибочные фрагменты не попали в последовательность токенов,\n"
                << "поэтому синтаксический анализатор может сообщить дополнительные ошибки.\n";
    }
    if (syntaxErrors.size() == 0) {
        outFile << "Ошибок не обнаружено.\n";
    }
    else {
        for (size_type i = 0; i < syntaxErrors.size(); ++i) {
            outFile << "Синтаксическая ошибка | строка " << syntaxErrors[i].line
                << ", позиция " << syntaxErrors[i].column
                << " | " << syntaxErrors[i].message << "\n";
            if (syntaxErrors[i].recovery.length() > 0) {
                outFile << "    Восстановление: " << syntaxErrors[i].recovery << "\n";
            }
        }
    }
    outFile << "\n";

    outFile << "=== ДЕРЕВО РАЗБОРА ===\n";
    if (syntaxErrors.size() > 0) {
        outFile << "(в разборе были ошибки; что именно сделал анализатор - см. строки «Восстановление» выше.\n"
                << " В дереве: <ОШИБКА: ожидалось ...> - вставленный в разбор пропущенный элемент,\n"
                << " <ПРОПУЩЕНО: ...> - токены, пропущенные при восстановлении)\n";
    }
    tree->print(outFile);
    outFile << "\n";

    outFile << "=== СЕМАНТИЧЕСКИЕ ОШИБКИ (" << semanticErrors.size() << ") ===\n";
    if (!inputIsValid) {
        outFile << "Семантический анализ не выполнялся: во входном тексте есть лексические или синтаксические ошибки.\n";
    }
    else if (semanticErrors.size() == 0) {
        outFile << "Ошибок не обнаружено.\n";
    }
    else {
        for (size_type i = 0; i < semanticErrors.size(); ++i) {
            outFile << "Семантическая ошибка | строка " << semanticErrors[i].line
                << ", позиция " << semanticErrors[i].column
                << " | " << semanticErrors[i].message << "\n";
        }
    }
    outFile << "\n";

    outFile << "=== ТАБЛИЦА ПЕРЕМЕННЫХ ===\n";
    if (!inputIsValid) {
        outFile << "Не построена (см. выше).\n";
    }
    else {
        outFile << "Имя | Тип | Объявлена (строка:позиция)\n";
        for (size_type i = 0; i < semantic.symbols().size(); ++i) {
            const Symbol& symbol = semantic.symbols().at(i);
            outFile << symbol.name << " | " << valueTypeToString(symbol.type)
                << " | " << symbol.line << ":" << symbol.column << "\n";
        }
    }
    outFile << "\n";

    outFile << "=== ПОСТФИКСНАЯ ЗАПИСЬ (ПОЛИЗ) ===\n";
    if (!inputIsValid) {
        outFile << "Не построена: во входном тексте есть лексические или синтаксические ошибки.\n";
    }
    else {
        outFile << "(PROGRAM/END: имя и слово; объявление: имена, их число, тип; присваивание: имя выражение =)\n";
        for (size_type i = 0; i < postfix.lineCount(); ++i) {
            outFile << postfix.line(i) << "\n";
        }
    }

    outFile.close();
    std::cout << "Analysis complete! Tokens: " << tokens.size()
        << ", lexical errors: " << errors.size()
        << ", syntax errors: " << syntaxErrors.size()
        << ", semantic errors: " << semanticErrors.size()
        << ". Results saved to " << outPath << "\n";
    return 0;
}
