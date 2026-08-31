#include "db/parser.hpp"

#include <cctype>
#include <stdexcept>
#include <string>
#include <vector>

namespace db {
namespace {

std::string upper(std::string s) {
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

std::vector<std::string> tokenize(const std::string& input) {
    std::vector<std::string> tokens;
    std::string current;
    bool quoted = false;

    auto flush = [&] {
        if (!current.empty()) {
            tokens.push_back(current);
            current.clear();
        }
    };

    for (char c : input) {
        if (c == '\'') {
            quoted = !quoted;
            if (!quoted) flush();
        } else if (quoted) {
            current += c;
        } else if (std::isspace(static_cast<unsigned char>(c))) {
            flush();
        } else if (c == '(' || c == ')' || c == ',' || c == ';' ||
                   c == '=' || c == '<' || c == '>') {
            flush();
            tokens.emplace_back(1, c);
        } else {
            current += c;
        }
    }
    flush();
    return tokens;
}

void expect(const std::vector<std::string>& t, std::size_t& i,
            const std::string& expected) {
    if (i >= t.size() || upper(t[i]) != upper(expected))
        throw std::runtime_error("Expected: " + expected);
    ++i;
}

DataType parseType(const std::string& s) {
    const auto t = upper(s);
    if (t == "INT") return DataType::Int;
    if (t == "DOUBLE") return DataType::Double;
    if (t == "BOOL") return DataType::Bool;
    if (t == "TEXT") return DataType::Text;
    throw std::runtime_error("Unknown type: " + s);
}

Value parseValue(const std::string& s) {
    const auto t = upper(s);
    if (t == "TRUE") return true;
    if (t == "FALSE") return false;

    try {
        std::size_t used = 0;
        auto n = std::stoll(s, &used);
        if (used == s.size()) return static_cast<int64_t>(n);
    } catch (...) {}

    try {
        std::size_t used = 0;
        auto d = std::stod(s, &used);
        if (used == s.size()) return d;
    } catch (...) {}

    return s;
}

Condition parseCondition(const std::vector<std::string>& t, std::size_t& i) {
    if (i + 2 >= t.size()) throw std::runtime_error("Invalid WHERE clause");

    Condition c;
    c.column = t[i++];
    c.op = t[i++];

    if ((c.op == "<" || c.op == ">") && i < t.size() && t[i] == "=") {
        c.op += '=';
        ++i;
    }

    c.value = parseValue(t[i++]);
    return c;
}

} // namespace

Command parseCommand(const std::string& input) {
    auto t = tokenize(input);
    if (!t.empty() && t.back() == ";") t.pop_back();
    if (t.empty()) throw std::runtime_error("Empty command");

    std::size_t i = 0;
    const auto command = upper(t[i++]);

    if (command == "CREATE") {
        expect(t, i, "TABLE");
        if (i >= t.size()) throw std::runtime_error("Missing table name");

        CreateTableCommand c;
        c.name = t[i++];
        expect(t, i, "(");

        while (i < t.size()) {
            if (t[i] == ")") break;
            Column column{t[i++], parseType(t[i++])};
            c.columns.push_back(std::move(column));
            if (i < t.size() && t[i] == ",") ++i;
        }

        expect(t, i, ")");
        return c;
    }

    if (command == "INSERT") {
        expect(t, i, "INTO");
        if (i >= t.size()) throw std::runtime_error("Missing table name");

        InsertCommand c;
        c.table = t[i++];
        expect(t, i, "VALUES");
        expect(t, i, "(");

        while (i < t.size() && t[i] != ")") {
            c.row.values.push_back(parseValue(t[i++]));
            if (i < t.size() && t[i] == ",") ++i;
        }

        expect(t, i, ")");
        return c;
    }

    if (command == "SELECT") {
        SelectCommand c;

        if (i >= t.size()) throw std::runtime_error("Missing projection");
        if (t[i] == "*") {
            c.projection.push_back("*");
            ++i;
        } else {
            while (i < t.size() && upper(t[i]) != "FROM") {
                if (t[i] != ",") c.projection.push_back(t[i]);
                ++i;
            }
        }

        expect(t, i, "FROM");
        if (i >= t.size()) throw std::runtime_error("Missing table name");
        c.table = t[i++];

        if (i < t.size()) {
            expect(t, i, "WHERE");
            c.hasCondition = true;
            c.condition = parseCondition(t, i);
        }
        return c;
    }

    if (command == "UPDATE") {
        UpdateCommand c;
        if (i >= t.size()) throw std::runtime_error("Missing table name");
        c.table = t[i++];

        expect(t, i, "SET");
        if (i + 2 >= t.size()) throw std::runtime_error("Invalid SET clause");

        c.column = t[i++];
        expect(t, i, "=");
        c.value = parseValue(t[i++]);

        if (i < t.size()) {
            expect(t, i, "WHERE");
            c.hasCondition = true;
            c.condition = parseCondition(t, i);
        }
        return c;
    }

    if (command == "DELETE") {
        DeleteCommand c;
        expect(t, i, "FROM");
        if (i >= t.size()) throw std::runtime_error("Missing table name");
        c.table = t[i++];

        if (i < t.size()) {
            expect(t, i, "WHERE");
            c.hasCondition = true;
            c.condition = parseCondition(t, i);
        }
        return c;
    }

    throw std::runtime_error("Unsupported command: " + command);
}

} // namespace db
