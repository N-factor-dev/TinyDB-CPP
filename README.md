# TinyDB

A small in-memory database written in C++17. It has one table, any number of
`key=value` fields per record, a command prompt, and CSV save/load.

## Get it, build it, run it

```
git clone https://github.com/N-factor-dev/tinydb-cpp.git
cd tinydb-cpp
make            # builds ./tinydb
./tinydb
make test       # runs the automated tests in tests/
```

Without make: `g++ -std=c++17 -Wall -Wextra -O2 -o tinydb main.cpp`

## Commands

| Command | Description |
|---|---|
| `INSERT key=value [key=value ...]` | Add a record with any number of fields. |
| `SELECT ALL` | Print every record as an aligned table. |
| `SELECT WHERE key=value` | Print records where `key` equals `value`. |
| `UPDATE WHERE key=value SET k=v [k=v ...]` | Change matching records (SET can add new columns). |
| `DELETE WHERE key=value` | Remove
