
#include "db/parser.hpp"

#include <cctype>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace std;

namespace db {
namespace {

// ============================================================
// Token Representation
// ============================================================

struct Token {
    string text;
    bool quoted = false;
};


// ============================================================
// Utility Functions
// ============================================================

string upper(string value) {

    for (char& c : value) {
        c = static_cast<char>(
            toupper(static_cast<unsigned char>(c))
        );
    }

    return value;
}


bool isSymbol(char c) {

    return c == '(' ||
           c == ')' ||
           c == ',' ||
           c == ';' ||
           c == '=' ||
           c == '<' ||
           c == '>' ||
           c == '!';
}


// ============================================================
// Tokenizer
// ============================================================

vector<Token> tokenize(const string& input) {

    vector<Token> tokens;

    string current;

    bool insideQuote = false;
    bool currentQuoted = false;

    auto flush = [&]() {

        if (!current.empty() || currentQuoted) {

            tokens.push_back({
                current,
                currentQuoted
            });

            current.clear();
            currentQuoted = false;
        }
    };

    for (size_t i = 0; i < input.size(); ++i) {

        const char c = input[i];

        // Handle quoted strings.
        if (c == '\'') {

            if (insideQuote) {

                // SQL escaped quote: ''
                if (i + 1 < input.size() &&
                    input[i + 1] == '\'') {

                    current += '\'';
                    ++i;
                }
                else {

                    insideQuote = false;
                    flush();
                }
            }
            else {

                flush();

                insideQuote = true;
                currentQuoted = true;
            }

            continue;
        }

        if (insideQuote) {

            current += c;
            continue;
        }

        // Ignore SQL single-line comments.
        if (c == '-' &&
            i + 1 < input.size() &&
            input[i + 1] == '-') {

            flush();
            break;
        }

        if (isspace(static_cast<unsigned char>(c))) {

            flush();
            continue;
        }

        // Handle punctuation and comparison operators.
        if (isSymbol(c)) {

            flush();

            string symbol(1, c);

            if (i + 1 < input.size()) {

                const char next = input[i + 1];

                if ((c == '<' || c == '>' || c == '!') &&
                    next == '=') {

                    symbol += next;
                    ++i;
                }
            }

            if (symbol == "!") {
                throw runtime_error(
                    "Invalid operator '!'. Use '!=' for not equal."
                );
            }

            tokens.push_back({
                symbol,
                false
            });

            continue;
        }

        current += c;
    }

    if (insideQuote) {

        throw runtime_error(
            "Unterminated string literal"
        );
    }

    flush();

    return tokens;
}


// ============================================================
// Token Matching
// ============================================================

bool isKeyword(
    const vector<Token>& tokens,
    size_t index,
    const string& keyword
) {

    return index < tokens.size() &&
           !tokens[index].quoted &&
           upper(tokens[index].text) == keyword;
}


void expect(
    const vector<Token>& tokens,
    size_t& index,
    const string& expected
) {

    if (index >= tokens.size() ||
        tokens[index].quoted ||
        upper(tokens[index].text) != upper(expected)) {

        throw runtime_error(
            "Expected: " + expected
        );
    }

    ++index;
}


string expectIdentifier(
    const vector<Token>& tokens,
    size_t& index,
    const string& description
) {

    if (index >= tokens.size()) {

        throw runtime_error(
            "Missing " + description
        );
    }

    const Token& token = tokens[index];

    if (token.quoted ||
        token.text.empty() ||
        isSymbol(token.text[0])) {

        throw runtime_error(
            "Invalid " + description
        );
    }

    ++index;

    return token.text;
}


void expectEnd(
    const vector<Token>& tokens,
    size_t index
) {

    if (index != tokens.size()) {

        throw runtime_error(
            "Unexpected token: " + tokens[index].text
        );
    }
}


// ============================================================
// Data Type Parsing
// ============================================================

DataType parseType(const string& value) {

    const string type = upper(value);

    if (type == "INT") {
        return DataType::Int;
    }

    if (type == "DOUBLE") {
        return DataType::Double;
    }

    if (type == "BOOL") {
        return DataType::Bool;
    }

    if (type == "TEXT") {
        return DataType::Text;
    }

    throw runtime_error(
        "Unknown data type: " + value
    );
}


// ============================================================
// Value Parsing
// ============================================================

Value parseValue(const Token& token) {

    const string& value = token.text;

    // Quoted values must always remain strings.
    if (token.quoted) {
        return value;
    }

    const string normalized = upper(value);

    if (normalized == "TRUE") {
        return true;
    }

    if (normalized == "FALSE") {
        return false;
    }

    // Try integer conversion.
    try {

        size_t used = 0;

        const long long number = stoll(value, &used);

        if (used == value.size()) {
            return static_cast<int64_t>(number);
        }
    }
    catch (const invalid_argument&) {
        // Not an integer.
    }
    catch (const out_of_range&) {
        throw runtime_error(
            "Integer value is out of range: " + value
        );
    }

    // Try floating-point conversion.
    try {

        size_t used = 0;

        const double number = stod(value, &used);

        if (used == value.size()) {
            return number;
        }
    }
    catch (const invalid_argument&) {
        // Not a numeric value.
    }
    catch (const out_of_range&) {
        throw runtime_error(
            "Floating-point value is out of range: " + value
        );
    }

    // Unquoted non-numeric values are treated as text.
    return value;
}


// ============================================================
// Condition Parsing
// ============================================================

Condition parseCondition(
    const vector<Token>& tokens,
    size_t& index
) {

    if (index + 2 >= tokens.size()) {

        throw runtime_error(
            "Invalid WHERE clause"
        );
    }

    Condition condition;

    condition.column = expectIdentifier(
        tokens,
        index,
        "condition column"
    );

    if (index >= tokens.size()) {

        throw runtime_error(
            "Missing comparison operator"
        );
    }

    const string op = tokens[index].text;

    if (tokens[index].quoted ||
        (op != "=" &&
         op != "!=" &&
         op != "<" &&
         op != ">" &&
         op != "<=" &&
         op != ">=")) {

        throw runtime_error(
            "Invalid comparison operator: " + op
        );
    }

    condition.op = op;
    ++index;

    if (index >= tokens.size()) {

        throw runtime_error(
            "Missing value in WHERE clause"
        );
    }

    condition.value = parseValue(tokens[index]);

    ++index;

    return condition;
}


// ============================================================
// CREATE TABLE Parsing
// ============================================================

CreateTableCommand parseCreate(
    const vector<Token>& tokens,
    size_t& index
) {

    expect(tokens, index, "TABLE");

    CreateTableCommand command;

    command.name = expectIdentifier(
        tokens,
        index,
        "table name"
    );

    expect(tokens, index, "(");

    while (index < tokens.size() &&
           tokens[index].text != ")") {

        Column column;

        column.name = expectIdentifier(
            tokens,
            index,
            "column name"
        );

        if (index >= tokens.size()) {

            throw runtime_error(
                "Missing data type for column: " + column.name
            );
        }

        if (tokens[index].quoted) {

            throw runtime_error(
                "Column data type cannot be quoted"
            );
        }

        column.type = parseType(tokens[index].text);

        ++index;

        command.columns.push_back(move(column));

        if (index < tokens.size() &&
            tokens[index].text == ",") {

            ++index;

            if (index >= tokens.size() ||
                tokens[index].text == ")") {

                throw runtime_error(
                    "Missing column definition after comma"
                );
            }
        }
        else if (index < tokens.size() &&
                 tokens[index].text != ")") {

            throw runtime_error(
                "Expected ',' or ')' in CREATE TABLE"
            );
        }
    }

    if (command.columns.empty()) {

        throw runtime_error(
            "CREATE TABLE requires at least one column"
        );
    }

    expect(tokens, index, ")");

    expectEnd(tokens, index);

    return command;
}


// ============================================================
// INSERT Parsing
// ============================================================

InsertCommand parseInsert(
    const vector<Token>& tokens,
    size_t& index
) {

    expect(tokens, index, "INTO");

    InsertCommand command;

    command.table = expectIdentifier(
        tokens,
        index,
        "table name"
    );

    expect(tokens, index, "VALUES");
    expect(tokens, index, "(");

    if (index < tokens.size() &&
        tokens[index].text == ")") {

        throw runtime_error(
            "INSERT requires at least one value"
        );
    }

    while (index < tokens.size() &&
           tokens[index].text != ")") {

        command.row.values.push_back(
            parseValue(tokens[index])
        );

        ++index;

        if (index < tokens.size() &&
            tokens[index].text == ",") {

            ++index;

            if (index >= tokens.size() ||
                tokens[index].text == ")") {

                throw runtime_error(
                    "Missing value after comma in INSERT"
                );
            }
        }
        else if (index < tokens.size() &&
                 tokens[index].text != ")") {

            throw runtime_error(
                "Expected ',' or ')' in INSERT"
            );
        }
    }

    expect(tokens, index, ")");

    expectEnd(tokens, index);

    return command;
}


// ============================================================
// SELECT Parsing
// ============================================================

SelectCommand parseSelect(
    const vector<Token>& tokens,
    size_t& index
) {

    SelectCommand command;

    if (index >= tokens.size()) {

        throw runtime_error(
            "Missing SELECT projection"
        );
    }

    if (tokens[index].text == "*") {

        command.projection.push_back("*");
        ++index;
    }
    else {

        while (index < tokens.size() &&
               !isKeyword(tokens, index, "FROM")) {

            if (tokens[index].text == ",") {

                ++index;
                continue;
            }

            command.projection.push_back(
                expectIdentifier(
                    tokens,
                    index,
                    "projection column"
                )
            );
        }
    }

    if (command.projection.empty()) {

        throw runtime_error(
            "SELECT requires at least one column"
        );
    }

    expect(tokens, index, "FROM");

    command.table = expectIdentifier(
        tokens,
        index,
        "table name"
    );

    if (index < tokens.size()) {

        expect(tokens, index, "WHERE");

        command.hasCondition = true;

        command.condition = parseCondition(
            tokens,
            index
        );
    }

    expectEnd(tokens, index);

    return command;
}


// ============================================================
// UPDATE Parsing
// ============================================================

UpdateCommand parseUpdate(
    const vector<Token>& tokens,
    size_t& index
) {

    UpdateCommand command;

    command.table = expectIdentifier(
        tokens,
        index,
        "table name"
    );

    expect(tokens, index, "SET");

    command.column = expectIdentifier(
        tokens,
        index,
        "column name"
    );

    expect(tokens, index, "=");

    if (index >= tokens.size()) {

        throw runtime_error(
            "Missing value in UPDATE statement"
        );
    }

    command.value = parseValue(tokens[index]);

    ++index;

    if (index < tokens.size()) {

        expect(tokens, index, "WHERE");

        command.hasCondition = true;

        command.condition = parseCondition(
            tokens,
            index
        );
    }

    expectEnd(tokens, index);

    return command;
}


// ============================================================
// DELETE Parsing
// ============================================================

DeleteCommand parseDelete(
    const vector<Token>& tokens,
    size_t& index
) {

    DeleteCommand command;

    expect(tokens, index, "FROM");

    command.table = expectIdentifier(
        tokens,
        index,
        "table name"
    );

    if (index < tokens.size()) {

        expect(tokens, index, "WHERE");

        command.hasCondition = true;

        command.condition = parseCondition(
            tokens,
            index
        );
    }

    expectEnd(tokens, index);

    return command;
}

} // namespace


// ============================================================
// Main Command Parser
// ============================================================

Command parseCommand(const string& input) {

    vector<Token> tokens = tokenize(input);

    // Remove one optional trailing semicolon.
    if (!tokens.empty() &&
        tokens.back().text == ";" &&
        !tokens.back().quoted) {

        tokens.pop_back();
    }

    if (tokens.empty()) {

        throw runtime_error(
            "Empty command"
        );
    }

    size_t index = 0;

    if (isKeyword(tokens, index, "CREATE")) {

        ++index;

        return parseCreate(tokens, index);
    }

    if (isKeyword(tokens, index, "INSERT")) {

        ++index;

        return parseInsert(tokens, index);
    }

    if (isKeyword(tokens, index, "SELECT")) {

        ++index;

        return parseSelect(tokens, index);
    }

    if (isKeyword(tokens, index, "UPDATE")) {

        ++index;

        return parseUpdate(tokens, index);
    }

    if (isKeyword(tokens, index, "DELETE")) {

        ++index;

        return parseDelete(tokens, index);
    }

    throw runtime_error(
        "Unsupported command: " + tokens[0].text
    );
}

} // namespace db
