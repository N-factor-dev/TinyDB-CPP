// TinyDB v2 - an in-memory key-value table with a tiny command interface.
// Build: g++ -std=c++17 -Wall -Wextra -o tinydb main.cpp

#include <algorithm>
#include <cctype>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

using Record = map<string, string>;

// ---------- string helpers ----------

string trim(const string& s) {
    size_t a = 0, b = s.size();
    while (a < b && isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

string upper(string s) {
    for (char& c : s) c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
    return s;
}

// Splits a line on spaces, but keeps "quoted text" together as one token.
// name="Asha Rao" age=21  ->  [name=Asha Rao] [age=21]
// Returns false and fills `err` if a quote is never closed.
bool tokenize(const string& line, vector<string>& out, string& err) {
    string cur;
    bool inQuote = false, hasToken = false;
    for (char c : line) {
        if (c == '"') {
            inQuote = !inQuote;
            hasToken = true;
        } else if (isspace(static_cast<unsigned char>(c)) && !inQuote) {
            if (hasToken) {
                out.push_back(cur);
                cur.clear();
                hasToken = false;
            }
        } else {
            cur += c;
            hasToken = true;
        }
    }
    if (inQuote) {
        err = "unterminated quote (\")";
        return false;
    }
    if (hasToken) out.push_back(cur);
    return true;
}

// Splits "key=value" at the first '='. Prints an error and returns false if invalid.
bool parse_pair(const string& token, string& key, string& val) {
    size_t eq = token.find('=');
    if (eq == string::npos) {
        cout << "Error: '" << token << "' is missing '='. Expected key=value.\n";
        return false;
    }
    key = trim(token.substr(0, eq));
    val = token.substr(eq + 1);
    if (key.empty()) {
        cout << "Error: '" << token << "' has an empty key.\n";
        return false;
    }
    if (val.empty()) {
        cout << "Error: '" << token << "' has an empty value.\n";
        return false;
    }
    return true;
}

// ---------- the table ----------

class Table {
public:
    // keyOrder = the keys in the order the user typed them, so new columns
    // appear in that order (a std::map alone would sort them alphabetically).
    void insert(const Record& r, const vector<string>& keyOrder) {
        for (const string& k : keyOrder)
            if (find(columns_.begin(), columns_.end(), k) == columns_.end())
                columns_.push_back(k);
        rows_.push_back(r);
    }

    size_t size() const { return rows_.size(); }

    void clear() {
        rows_.clear();
        columns_.clear();
    }

    // All rows, or only rows where record[key] == value.
    vector<const Record*> where(const string& key, const string& value) const {
        vector<const Record*> out;
        for (const Record& r : rows_) {
            auto it = r.find(key);
            if (it != r.end() && it->second == value) out.push_back(&r);
        }
        return out;
    }

    vector<const Record*> all() const {
        vector<const Record*> out;
        for (const Record& r : rows_) out.push_back(&r);
        return out;
    }

    bool has_column(const string& c) const {
        return find(columns_.begin(), columns_.end(), c) != columns_.end();
    }

    void print(const vector<const Record*>& rows) const {
        if (rows.empty()) {
            cout << "(no rows)\n";
            return;
        }
        // Column 0 is a row number "#"; the rest are the table's columns.
        vector<string> header = {"#"};
        header.insert(header.end(), columns_.begin(), columns_.end());

        vector<vector<string>> cells;
        for (size_t i = 0; i < rows.size(); ++i) {
            vector<string> line = {to_string(i + 1)};
            for (const string& c : columns_) {
                auto it = rows[i]->find(c);
                line.push_back(it == rows[i]->end() ? "-" : it->second);  // "-" = missing
            }
            cells.push_back(line);
        }

        vector<size_t> w;
        for (size_t c = 0; c < header.size(); ++c) {
            size_t m = header[c].size();
            for (const auto& line : cells) m = max(m, line[c].size());
            w.push_back(m);
        }

        auto border = [&]() {
            cout << '+';
            for (size_t x : w) cout << string(x + 2, '-') << '+';
            cout << '\n';
        };
        auto printRow = [&](const vector<string>& line) {
            cout << '|';
            for (size_t i = 0; i < line.size(); ++i)
                cout << ' ' << line[i] << string(w[i] - line[i].size(), ' ') << " |";
            cout << '\n';
        };

        border();
        printRow(header);
        border();
        for (const auto& line : cells) printRow(line);
        border();
        cout << rows.size() << (rows.size() == 1 ? " row\n" : " rows\n");
    }

private:
    vector<string> columns_;
    vector<Record> rows_;
};

// ---------- commands ----------

void print_help() {
    cout <<
        "Commands:\n"
        "  INSERT key=value [key=value ...]   add a record (any number of fields)\n"
        "  SELECT ALL                         show every record\n"
        "  SELECT WHERE key=value             show records matching key=value\n"
        "  COUNT                              show how many records are stored\n"
        "  CLEAR                              delete all records\n"
        "  HELP                               show this message\n"
        "  QUIT                               exit (EXIT also works)\n"
        "Notes: commands are case-insensitive; keys/values are case-sensitive.\n"
        "       Use quotes for values with spaces:  INSERT name=\"Asha Rao\" age=21\n";
}

void handle_insert(const vector<string>& tokens, Table& table) {
    if (tokens.size() < 2) {
        cout << "Error: INSERT needs at least one key=value pair. Example: INSERT name=Asha age=21\n";
        return;
    }
    Record rec;
    vector<string> order;
    for (size_t i = 1; i < tokens.size(); ++i) {
        string key, val;
        if (!parse_pair(tokens[i], key, val)) return;  // nothing is stored
        if (rec.count(key)) {
            cout << "Error: key '" << key << "' appears more than once.\n";
            return;
        }
        rec[key] = val;
        order.push_back(key);
    }
    table.insert(rec, order);  // only reached if every pair was valid
    cout << "OK (1 row inserted)\n";
}

void handle_select(const vector<string>& tokens, const Table& table) {
    if (tokens.size() == 2 && upper(tokens[1]) == "ALL") {
        table.print(table.all());
    } else if (tokens.size() == 3 && upper(tokens[1]) == "WHERE") {
        string key, val;
        if (!parse_pair(tokens[2], key, val)) return;
        if (!table.has_column(key)) {
            cout << "Error: no column named '" << key << "'.\n";
            return;
        }
        table.print(table.where(key, val));
    } else {
        cout << "Error: use 'SELECT ALL' or 'SELECT WHERE key=value'.\n";
    }
}

int main() {
    Table table;
    string line;
    cout << "TinyDB - type HELP for commands.\n";

    while (true) {
        cout << "tinydb> " << flush;
        if (!getline(cin, line)) break;  // EOF (Ctrl-D / end of piped input)
        line = trim(line);
        if (line.empty()) continue;

        vector<string> tokens;
        string err;
        if (!tokenize(line, tokens, err)) {
            cout << "Error: " << err << ".\n";
            continue;
        }
        if (tokens.empty()) continue;

        string cmd = upper(tokens[0]);
        if (cmd == "QUIT" || cmd == "EXIT") {
            break;
        } else if (cmd == "HELP") {
            print_help();
        } else if (cmd == "INSERT") {
            handle_insert(tokens, table);
        } else if (cmd == "SELECT") {
            handle_select(tokens, table);
        } else if (cmd == "COUNT") {
            cout << table.size() << (table.size() == 1 ? " row\n" : " rows\n");
        } else if (cmd == "CLEAR") {
            table.clear();
            cout << "OK (table cleared)\n";
        } else {
            cout << "Error: unknown command '" << tokens[0] << "'. Type HELP.\n";
        }
    }
    cout << "\nBye.\n";
    return 0;
}