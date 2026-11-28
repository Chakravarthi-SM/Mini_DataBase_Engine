
# Mini Database Engine

A lightweight relational database engine built from scratch using **C++17**. MiniDB implements SQL-like query processing, persistent page-based storage, an LRU buffer pool, and an in-memory B+ Tree.

The project is designed to demonstrate fundamental database internals, including SQL parsing, record management, page storage, buffer management, indexing data structures, and catalog persistence.

---

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Architecture](#architecture)
- [Project Structure](#project-structure)
- [Technology Stack](#technology-stack)
- [Supported SQL Operations](#supported-sql-operations)
- [Storage Architecture](#storage-architecture)
- [B+ Tree](#b-tree)
- [Build Instructions](#build-instructions)
- [Running MiniDB](#running-minidb)
- [Example SQL Session](#example-sql-session)
- [Running Tests](#running-tests)
- [Design Decisions](#design-decisions)
- [Current Limitations](#current-limitations)
- [Future Improvements](#future-improvements)

---

## Overview

MiniDB is a simplified relational database engine implemented in C++17 without relying on an external database system.

It provides a SQL-like interface through which users can create tables, insert records, retrieve data, update existing records, and delete records.

The engine separates query parsing, database execution, table management, record serialization, buffer management, and disk I/O into individual components.

Persistent records are stored using fixed-size **4 KB pages**. A custom buffer pool manages frequently accessed pages in memory and uses an LRU replacement policy.

The project also includes an in-memory B+ Tree implementation supporting insertion, searching, range queries, and deletion.

---

## Features

### 1. SQL Query Processing

- SQL command parsing and validation.
- Structured command representation using `std::variant`.
- Support for basic relational operations.
- Simple conditional filtering using `WHERE`.
- Column projection in `SELECT`.

### 2. Persistent Storage

- Fixed-size 4096-byte pages.
- Page-based file storage.
- Record serialization and deserialization.
- Slot-based record organization.
- Persistent table schemas and record identifiers through a catalog file.

### 3. Buffer Pool Management

- Custom buffer pool manager.
- LRU page replacement.
- Page pinning and unpinning.
- Dirty-page tracking.
- RAII-based page guards.
- Automatic write-back of dirty pages during eviction and flushing.

### 4. B+ Tree

- Sorted key insertion.
- Duplicate-key updates.
- Internal-node splitting.
- Leaf-node splitting.
- Exact-key searching.
- Range searching.
- Linked leaf nodes.
- Key deletion through tree rebuilding.

### 5. Command-Line Interface

- Interactive SQL command execution.
- Multiline statement input.
- Semicolon-based statement completion.
- `EXIT` and `QUIT` commands.
- Database flushing during normal shutdown.

---

## Architecture

MiniDB follows a modular architecture in which each component has a specific responsibility.

```text
                  +----------------------+
                  |     User / CLI       |
                  +----------+-----------+
                             |
                             v
                  +----------------------+
                  |    SQL Parser        |
                  +----------+-----------+
                             |
                             v
                  +----------------------+
                  |  Database Executor   |
                  +----------+-----------+
                             |
                             v
                  +----------------------+
                  |    Table Manager     |
                  +----------+-----------+
                             |
                             v
                  +----------------------+
                  |   Storage Manager    |
                  +----------+-----------+
                             |
                             v
                  +----------------------+
                  |   Buffer Pool        |
                  |   LRU Replacement    |
                  +----------+-----------+
                             |
                             v
                  +----------------------+
                  |    Disk Manager      |
                  +----------+-----------+
                             |
                             v
                  +----------------------+
                  |   Database File      |
                  +----------------------+

                  +----------------------+
                  |    B+ Tree Index     |
                  |   (Standalone Layer) |
                  +----------------------+

                  +----------------------+
                  |   Catalog File       |
                  +----------------------+
```

The B+ Tree is currently implemented as a standalone in-memory data structure. It is not yet connected to SQL query execution or persistent index storage.

---

## Project Structure

```text
MiniDatabaseEngine/
│
├── .vscode/
│
├── build/
│
├── examples/
│   └── sample.sql
│
├── include/
│   └── db/
│       ├── database.hpp
│       ├── parser.hpp
│       ├── table.hpp
│       ├── storage.hpp
│       ├── page.hpp
│       ├── disk_manager.hpp
│       ├── buffer_pool.hpp
│       └── bptree.hpp
│
├── src/
│   ├── main.cpp
│   ├── database.cpp
│   ├── parser.cpp
│   ├── table.cpp
│   ├── storage.cpp
│   ├── page.cpp
│   ├── disk_manager.cpp
│   ├── buffer_pool.cpp
│   └── bptree.cpp
│
├── tests/
│   └── test_main.cpp
│
├── CMakeLists.txt
└── README.md
```

---

## Technology Stack

| Technology | Purpose |
|---|---|
| C++17 | Core implementation |
| STL | Data structures and utilities |
| `std::variant` | Type-safe SQL values and command representation |
| CMake | Build configuration |
| File I/O | Persistent database storage |
| B+ Tree | In-memory indexing data structure |
| LRU | Buffer pool replacement policy |
| CTest | Automated test execution |

---

## Supported SQL Operations

MiniDB currently supports the following SQL operations.

### 1. CREATE TABLE

Creates a table with a specified schema.

```sql
CREATE TABLE students (
    id INT,
    name TEXT,
    age INT
);
```

### 2. INSERT

Inserts a record into an existing table.

```sql
INSERT INTO students
VALUES (101, 'Rahul', 21);
```

### 3. SELECT

Retrieves all columns:

```sql
SELECT * FROM students;
```

Retrieves selected columns:

```sql
SELECT name, age FROM students;
```

### 4. WHERE

Filters records using a simple condition.

```sql
SELECT * FROM students
WHERE age > 20;
```

### 5. UPDATE

Updates records matching a condition.

```sql
UPDATE students
SET age = 23
WHERE id = 101;
```

### 6. DELETE

Deletes records matching a condition.

```sql
DELETE FROM students
WHERE id = 101;
```

### Supported Data Types

| Data Type | Description |
|---|---|
| INT | Integer values |
| DOUBLE | Floating-point values |
| BOOL | Boolean values |
| TEXT | String values |

The SQL parser supports a basic subset of SQL rather than the complete SQL standard.

---

## Storage Architecture

### Fixed-Size Pages

MiniDB uses fixed-size pages of 4096 bytes.

```text
Database File
+----------+----------+----------+----------+
| Page 0   | Page 1   | Page 2   | Page 3   |
| 4096 B   | 4096 B   | 4096 B   | 4096 B   |
+----------+----------+----------+----------+
```

Each page acts as a unit of data transfer between the database file and the buffer pool.

### Slot-Based Record Storage

Records are serialized and stored within pages using a slot directory.

Conceptually:

```text
+----------------------------------+
|           Page Header            |
+----------------------------------+
|          Slot Directory          |
|  Slot 0 | Slot 1 | Slot 2 | ...  |
+----------------------------------+
|                                  |
|           Free Space             |
|                                  |
+----------------------------------+
|            Record Data           |
|          Record 2                |
|          Record 1                |
|          Record 0                |
+----------------------------------+
```

The storage manager maintains record identifiers (`RID`) that identify the page and slot associated with a record.

### Disk Manager

The Disk Manager is responsible for:

- Allocating new pages.
- Reading pages from the database file.
- Writing pages to the database file.
- Tracking the total number of pages.
- Flushing file streams.

### Buffer Pool Manager

The buffer pool caches database pages in memory.

It uses an LRU replacement policy to select pages for eviction when the buffer pool is full.

Page pin counts prevent pages currently in use from being evicted.

Dirty pages are written back to disk before eviction or during explicit flushing.

---

## B+ Tree

MiniDB contains a B+ Tree implementation that supports ordered key-value storage.

### Internal Node

Internal nodes contain separator keys and child pointers used to navigate the tree.

### Leaf Node

Leaf nodes contain sorted keys and their associated record identifiers.

Leaf nodes are linked to support ordered range traversal.

```text
                   [20 | 40]
                  /    |    \
                 /     |     \
                v      v      v

          [10, 15] [20, 30] [40, 50]
              |        |        |
              +------->+------->+
                 Linked Leaves
```

### Supported Operations

| Operation | Description |
|---|---|
| `insert(key, rid)` | Inserts or updates a key |
| `search(key)` | Searches for an exact key |
| `rangeSearch(start, end)` | Retrieves record IDs within a key range |
| `remove(key)` | Removes a key |
| `contains(key)` | Checks whether a key exists |
| `size()` | Returns the number of keys |
| `clear()` | Clears the tree |

### Complexity

| Operation | Complexity |
|---|---|
| Search | O(log N) |
| Insert | O(log N) |
| Range Search | O(log N + K) |
| Delete | O(N + N log N) in the current rebuilding implementation |

Here, N represents the number of indexed keys and K represents the number of results returned.

**Note:** The B+ Tree currently operates independently of the SQL query executor. Persistent indexing and SQL index integration are future improvements.

---

## Build Instructions

### Prerequisites

- C++17-compatible compiler.
- CMake 3.16 or later.
- Git (optional).

Recommended compilers:

- GCC
- Clang
- Microsoft Visual C++

### Clone the Repository

```bash
git clone <your-repository-url>
cd MiniDatabaseEngine
```

Replace the repository URL with your actual GitHub repository URL.

### Configure the Project

```bash
cmake -S . -B build
```

### Build the Project

```bash
cmake --build build
```

---

## Running MiniDB

After building, run the executable from the project directory.

### Windows

```powershell
.\build\Debug\minidb.exe
```

Depending on your CMake generator and build configuration, the executable may instead be located at:

```powershell
.\build\minidb.exe
```

### Linux

```bash
./build/minidb
```

The database file is created as:

```text
minidb.db
```

The catalog is stored separately:

```text
minidb.db.catalog
```

Keep both files when you want to preserve the database across restarts.

---

## Example Session

```sql
MiniDB> CREATE TABLE students (
      ->     id INT,
      ->     name TEXT,
      ->     age INT
      -> );

MiniDB> INSERT INTO students VALUES (101, 'Rahul', 21);

MiniDB> INSERT INTO students VALUES (102, 'Priya', 22);

MiniDB> SELECT * FROM students;

MiniDB> SELECT name, age FROM students WHERE age > 20;

MiniDB> UPDATE students SET age = 23 WHERE id = 101;

MiniDB> DELETE FROM students WHERE id = 102;

MiniDB> EXIT
```

Each SQL statement must end with a semicolon.

---

## Running Tests

MiniDB includes an automated test executable registered with CTest.

Configure and build:

```bash
cmake -S . -B build
cmake --build build
```

Run tests:

```bash
ctest --test-dir build --output-on-failure
```

The test suite covers:

- Table creation and insertion.
- Multiple records and column projection.
- Conditional selection.
- Record updates.
- Record deletion.
- Invalid SQL operations.
- Persistence across database restarts.
- B+ Tree insertion and searching.
- Duplicate-key handling.
- Range searching.
- B+ Tree deletion.
- Tree clearing.

---

## Design Decisions

### 1. Modular Architecture

Each major database responsibility is separated into an independent component. This makes the implementation easier to maintain, understand, and extend.

### 2. Page-Based Storage

Fixed-size pages provide a consistent unit for database file I/O and memory caching.

### 3. Buffer Pool

The buffer pool reduces repeated disk reads by keeping frequently accessed pages in memory.

### 4. Type-Safe Values

`std::variant` represents heterogeneous values without requiring unsafe manual type conversions for ordinary value access.

### 5. B+ Tree

The B+ Tree demonstrates balanced-tree indexing, node splitting, sorted traversal, and range-query data structures.

### 6. Catalog Persistence

Table definitions and record identifiers are saved in a separate catalog file so that table metadata can be restored when the database is reopened.

---

## Current Limitations

MiniDB is an educational database engine and is not intended to replace a production database system.

Current limitations include:

- No transaction manager.
- No write-ahead logging (WAL).
- No crash recovery.
- No SQL JOIN operations.
- No GROUP BY or aggregate functions.
- No query optimizer.
- No SQL-integrated B+ Tree indexing.
- No persistent B+ Tree index pages.
- B+ Tree deletion rebuilds the tree instead of performing sibling redistribution and merging.
- Deleted record space is not fully reclaimed.
- Record updates cannot grow beyond their original allocated space.
- Catalog and data-file updates are not atomic as a single transaction.
- The binary storage format is not designed for cross-platform portability.
- No production-grade concurrent transaction isolation.

---

## Future Improvements

Potential extensions include:

1. Integrate B+ Tree indexes with SQL query execution.
2. Persist index nodes to disk.
3. Implement efficient B+ Tree deletion with redistribution and merging.
4. Add transaction management.
5. Implement write-ahead logging and crash recovery.
6. Add SQL JOIN operations.
7. Introduce a query optimizer.
8. Implement free-space management and record compaction.
9. Improve concurrent access and transaction isolation.
10. Add more extensive automated and stress tests.

---

## Learning Objectives

This project explores several important database concepts:

- SQL parsing and command execution.
- Relational table management.
- Record serialization.
- Page-based storage.
- Buffer pool management.
- LRU page replacement.
- B+ Tree indexing.
- Persistent database metadata.
- C++ object-oriented design and resource management.

---

## License

Choose an appropriate open-source license before publishing this project.
