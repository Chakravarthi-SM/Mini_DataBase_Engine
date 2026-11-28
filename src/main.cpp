
#include "db/database.hpp"

#include <cctype>
#include <exception>
#include <iostream>
#include <string>

using namespace std;

namespace {

// ============================================================
// Check Whether SQL Statement Is Complete
// ============================================================

bool isStatementComplete(const string& sql) {

    bool insideSingleQuote = false;
    bool insideDoubleQuote = false;
    bool insideLineComment = false;

    for (size_t i = 0; i < sql.size(); ++i) {

        const char current = sql[i];

        // Handle SQL line comments.
        if (insideLineComment) {

            if (current == '\n') {
                insideLineComment = false;
            }

            continue;
        }

        // Ignore comment markers inside quoted strings.
        if (!insideSingleQuote && !insideDoubleQuote) {

            if (
                current == '-' &&
                i + 1 < sql.size() &&
                sql[i + 1] == '-'
            ) {

                insideLineComment = true;
                ++i;

                continue;
            }
        }

        // Handle single-quoted strings.
        if (!insideDoubleQuote && current == '\'') {

            if (
                insideSingleQuote &&
                i + 1 < sql.size() &&
                sql[i + 1] == '\''
            ) {

                // SQL escaped single quote: ''
                ++i;
                continue;
            }

            insideSingleQuote = !insideSingleQuote;

            continue;
        }

        // Handle double-quoted strings.
        if (!insideSingleQuote && current == '"') {

            insideDoubleQuote = !insideDoubleQuote;

            continue;
        }

        // A semicolon outside quotes completes the statement.
        if (
            current == ';' &&
            !insideSingleQuote &&
            !insideDoubleQuote
        ) {

            return true;
        }
    }

    return false;
}


// ============================================================
// Normalize Command for EXIT / QUIT
// ============================================================

string normalizeCommand(const string& command) {

    size_t start = command.find_first_not_of(" \t\r\n");

    if (start == string::npos) {
        return "";
    }

    size_t end = command.find_last_not_of(" \t\r\n");

    string result = command.substr(
        start,
        end - start + 1
    );

    for (char& c : result) {

        c = static_cast<char>(
            toupper(static_cast<unsigned char>(c))
        );
    }

    return result;
}


// ============================================================
// Check Exit Command
// ============================================================

bool isExitCommand(const string& command) {

    const string normalized =
        normalizeCommand(command);

    return normalized == "EXIT" ||
           normalized == "QUIT" ||
           normalized == "EXIT;" ||
           normalized == "QUIT;";
}

} // namespace


// ============================================================
// Main Function
// ============================================================

int main() {

    cout << "========================================\n";
    cout << "          MiniDB Database Engine        \n";
    cout << "========================================\n";

    try {

        // Initialize database.
        // Persistent data is stored in minidb.db.
        db::Database database("minidb.db");

        cout << "\nDatabase initialized successfully.\n";

        cout << "Enter SQL commands to execute queries.\n";
        cout << "End each SQL statement with a semicolon (;).\n";
        cout << "Type EXIT or QUIT to close MiniDB.\n";

        cout << "\n";

        string sql;
        string line;

        bool running = true;

        while (running) {

            // Display the appropriate prompt.
            if (sql.empty()) {
                cout << "MiniDB> ";
            }
            else {
                cout << "      -> ";
            }

            if (!getline(cin, line)) {
                break;
            }

            // Ignore empty lines when no statement is pending.
            if (sql.empty() && line.find_first_not_of(" \t\r\n") == string::npos) {
                continue;
            }

            // Allow EXIT and QUIT when no SQL is pending.
            if (sql.empty() && isExitCommand(line)) {
                break;
            }

            // Append the latest input line.
            sql += line;
            sql += '\n';

            // Wait until the SQL statement is complete.
            if (!isStatementComplete(sql)) {
                continue;
            }

            // Execute the completed statement.
            const string result = database.execute(sql);

            cout << "\n" << result << "\n\n";

            // Clear the statement buffer.
            sql.clear();
        }

        // Handle unfinished input at EOF.
        if (!sql.empty()) {

            cout << "\nIncomplete SQL statement. "
                 << "Expected a terminating semicolon.\n";
        }

        // Persist database state before shutdown.
        database.flush();

        cout << "\nDatabase closed successfully.\n";
    }
    catch (const exception& error) {

        cerr << "\nFatal Error: "
             << error.what()
             << '\n';

        return 1;
    }

    return 0;
}
