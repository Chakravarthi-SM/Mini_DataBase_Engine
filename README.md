# Mini Database Engine

A modular **C++17 mini relational database engine** with SQL-like query
processing, fixed-size 4 KB page storage, a custom LRU buffer pool, B+
tree indexing, typed values, reader-writer concurrency control, and a
command-line interface.

## Table of Contents

-   [Overview](#overview)
-   [Key Features](#key-features)
-   [Architecture](#architecture)
-   [Project Structure](#project-structure)
-   [Core Components](#core-components)
-   [Supported SQL Operations](#supported-sql-operations)
-   [Storage Model](#storage-model)
-   [Query Execution Flow](#query-execution-flow)
-   [Build Requirements](#build-requirements)
-   [Build Instructions](#build-instructions)
-   [Running the CLI](#running-the-cli)
-   [Example Session](#example-session)
-   [Testing](#testing)
-   [Concurrency Model](#concurrency-model)
-   [Error Handling](#error-handling)
-   [Complexity](#complexity)
-   [Design Decisions](#design-decisions)
-   [Limitations](#limitations)
-   [Future Extensions](#future-extensions)

## Overview

Mini Database Engine is a from-scratch relational database
implementation written in **C++17**.

The engine provides a SQL-like interface for defining tables, inserting
records, querying data, modifying records, and deleting records.
Internally, the system is divided into independent layers so SQL
parsing, query execution, indexing, memory management, and disk storage
can evolve independently.

At the physical level, persistent data is organized into fixed-size
**4,096-byte pages**. Pages are cached through a custom **LRU buffer
pool**, while modified pages can be written back to disk when they are
evicted or the database is shut down.

For indexed access, the engine provides a **B+ tree indexing layer**
supporting logarithmic point lookups and ordered/range traversal. This
allows indexed queries to avoid scanning every record.

C++17 `std::variant` and `std::visit` provide type-safe representation
and processing of heterogeneous SQL values.

## Key Features

### 1. Physical Storage and 4 KB Page Layout

The storage layer uses:

``` text
PAGE_SIZE = 4096 bytes
```

Pages provide a fixed physical unit between logical database operations
and disk I/O.

The storage layer is responsible for:

-   page identifiers;
-   reading pages from disk;
-   writing pages to disk;
-   fixed-size page representation;
-   separating logical records from physical storage;
-   supporting buffer-pool based page caching.

Conceptually:

``` text
Database File
+----------+----------+----------+----------+
| Page 0   | Page 1   | Page 2   | Page 3   |
| 4096 B   | 4096 B   | 4096 B   | 4096 B   |
+----------+----------+----------+----------+
```

### 2. Custom LRU Buffer Pool Manager

The buffer pool provides an in-memory cache for disk pages and uses an
**LRU (Least Recently Used)** replacement policy.

A page request follows this general path:

``` text
Request Page
    |
    v
Buffer Pool
    |
    +-- Cache hit --> Return existing frame
    |
    +-- Cache miss -> Select frame
                         |
                         v
                    Evict LRU page
                         |
                         v
                    Flush if dirty
                         |
                         v
                    Read requested page
```

The buffer manager tracks page usage through pin/unpin operations. Pages
that are currently pinned are protected from replacement.

Modified pages become dirty and are flushed to persistent storage when
required.

### 3. B+ Tree Indexing Layer

The engine includes a **B+ tree index** for indexed record access.

Without an index, an equality query may require a sequential table scan:

``` text
O(N)
```

A balanced B+ tree provides approximately:

``` text
O(log N)
```

tree navigation for point lookups.

The index is organized around record identifiers (`RID`):

``` text
Query
  |
  v
B+ Tree
  |
  v
Matching key
  |
  v
RID
  |
  v
Record
```

Internal nodes guide navigation, while leaf nodes contain ordered
indexed entries. The ordered leaf structure also supports range
traversal.

### 4. SQL-Like Query Pipeline and Type Safety

The query pipeline is organized as:

``` text
SQL text
   |
   v
Lexer
   |
   v
Tokens
   |
   v
Parser
   |
   v
Structured command
   |
   v
Validation
   |
   v
Query execution
   |
   +--> Table
   +--> Index
   +--> Buffer Pool
   +--> Storage
```

Supported core commands are:

-   `CREATE TABLE`
-   `INSERT`
-   `SELECT`
-   `UPDATE`
-   `DELETE`

Supported fundamental value types are:

-   `INT`
-   `DOUBLE`
-   `BOOL`
-   `TEXT`

`std::variant` represents the supported value alternatives, while
`std::visit` performs type-dependent operations.

### 5. Thread-Safe Concurrency Control

Shared database state is protected using C++ reader-writer
synchronization primitives:

``` cpp
std::shared_mutex
std::shared_lock
std::unique_lock
```

The model allows compatible read operations to share a lock while
mutations acquire exclusive ownership of the protected state.

RAII lock objects ensure that locks are released automatically when they
leave scope.

------------------------------------------------------------------------

# Architecture

The engine follows a layered architecture:

``` text
                    +----------------------+
                    |      CLI / User      |
                    +----------+-----------+
                               |
                               v
                    +----------------------+
                    |    Lexer / Parser    |
                    +----------+-----------+
                               |
                               v
                    +----------------------+
                    | Validation / Command |
                    |     Processing       |
                    +----------+-----------+
                               |
                               v
                    +----------------------+
                    |   Query Execution    |
                    +----------+-----------+
                               |
                 +-------------+-------------+
                 |                           |
                 v                           v
        +----------------+          +----------------+
        | Table / Schema |          | B+ Tree Index  |
        | Rows / Columns |          |    Manager     |
        +--------+-------+          +--------+-------+
                 |                           |
                 +-------------+-------------+
                               |
                               v
                    +----------------------+
                    |     Buffer Pool      |
                    |       Manager        |
                    +----------+-----------+
                               |
                               v
                    +----------------------+
                    |  Page / Storage      |
                    |      Manager         |
                    +----------+-----------+
                               |
                               v
                    +----------------------+
                    |    Database File     |
                    +----------------------+
```

### Layer responsibilities

  Layer             Responsibility
  ----------------- ------------------------------------------------------
  CLI               User interaction and command input
  Lexer             Converts SQL text into tokens
  Parser            Builds structured commands
  Validation        Checks syntax, schema, and value compatibility
  Query execution   Performs database operations
  Table/schema      Manages relational structure and records
  B+ tree           Provides indexed record lookup and ordered traversal
  Buffer pool       Caches pages and manages replacement
  Storage           Reads and writes persistent pages
  Concurrency       Synchronizes shared database state

## Project Structure

The implementation is organized around independent database
responsibilities:

``` text
MiniDatabaseEngine/
├── CMakeLists.txt
├── README.md
├── include/
│   └── db/
│       ├── database.hpp
│       ├── table.hpp
│       ├── parser.hpp
│       ├── storage.hpp
│       └── ...
├── src/
│   ├── database.cpp
│   ├── table.cpp
│   ├── parser.cpp
│   ├── storage.cpp
│   ├── main.cpp
│   └── ...
├── tests/
│   └── test_main.cpp
└── build/
```

Indexing and buffer-management components can be maintained as dedicated
modules so they do not become coupled to the SQL parser.

# Core Components

## SQL Lexer and Parser

The lexer converts raw SQL text into tokens. The parser then consumes
those tokens and builds structured commands.

For example:

``` sql
CREATE TABLE users (id INT, name TEXT);
```

is processed conceptually as:

``` text
Characters
    |
    v
Tokens
    |
    v
CREATE TABLE statement
    |
    v
Table definition
    |
    v
Database operation
```

Keeping parsing separate from execution means the CLI does not need to
understand table storage or index implementation details.

## Query Execution

After parsing, commands are passed to the execution layer.

For example:

``` sql
INSERT INTO users VALUES (1, 'Alice');
```

follows:

``` text
SQL
 ↓
Parse
 ↓
Validate schema
 ↓
Validate value types
 ↓
Create record
 ↓
Insert record
 ↓
Update index
 ↓
Mark affected page dirty
 ↓
Storage layer
```

Similarly, a `SELECT` can choose an indexed access path when an
applicable B+ tree exists or fall back to a sequential scan.

## Tables, Schemas, Rows, and Columns

The logical relational layer separates:

-   **Database** --- owns and manages multiple tables.
-   **Table** --- represents a relational table and its records.
-   **Schema** --- defines columns and their types.
-   **Row** --- represents one record.
-   **Column** --- defines a named field and its associated type.
-   **Value** --- stores a typed SQL value.

Example:

``` sql
CREATE TABLE users (
    id INT,
    score DOUBLE,
    active BOOL,
    name TEXT
);
```

A row contains values corresponding to those declared types.

## Typed Values

The value layer uses `std::variant` rather than untyped raw pointers.

Conceptually:

``` text
Value
 |
 +-- INT
 +-- DOUBLE
 +-- BOOL
 +-- TEXT
```

This makes type-dependent operations explicit and provides a controlled
set of supported database types.

## B+ Tree Index

A simplified B+ tree is conceptually:

``` text
                    [ 50 ]
                   /                    [20, 35]   [70, 90]
              /   |   \    /   |                ... ... ...  ... ... ...
```

Internal nodes guide navigation. Leaf nodes contain ordered keys and
associated `RID`s.

A point query can therefore follow the tree instead of examining every
table record.

Range traversal can walk the ordered leaf level after reaching the
appropriate starting key.

## Buffer Pool

The buffer pool separates memory management from physical file I/O.

### Page fetch

1.  Check whether the page is already cached.
2.  Return the cached frame on a hit.
3.  On a miss, locate an available frame.
4.  Select an eligible LRU victim when required.
5.  Flush the victim if dirty.
6.  Read the requested page from storage.
7.  Place the page in the selected frame.
8.  Return it to the caller.

### Pin/unpin

``` text
Fetch
  |
  v
Pin
  |
  v
Use / Modify
  |
  v
Unpin
  |
  v
Eligible for replacement
```

### Dirty pages

``` text
Loaded
  |
  v
Modified
  |
  v
Dirty
  |
  v
Eviction / Shutdown
  |
  v
Write to disk
```

# Supported SQL Operations

## CREATE TABLE

``` sql
CREATE TABLE users (
    id INT,
    name TEXT
);
```

## INSERT

``` sql
INSERT INTO users VALUES (1, 'Alice');
```

## SELECT

``` sql
SELECT * FROM users;
```

Column projection:

``` sql
SELECT id, name FROM users;
```

## WHERE

``` sql
SELECT * FROM users WHERE id = 1;
```

The query layer supports comparison operators including:

``` text
=
!=
<
<=
>
>=
```

## UPDATE

``` sql
UPDATE users
SET name = 'Bob'
WHERE id = 1;
```

## DELETE

``` sql
DELETE FROM users
WHERE id = 1;
```

# Storage Model

The logical database model is separated from physical storage:

``` text
Logical Layer
-----------------------
Database
Table
Schema
Row
Column
Value
        |
        v
Storage Layer
-----------------------
RID
Page
Buffer Frame
Disk Page
Database File
```

The buffer pool sits between logical operations and disk storage,
allowing frequently accessed pages to remain in memory.

# Query Execution Flow

## SELECT

For:

``` sql
SELECT * FROM users WHERE id = 10;
```

the conceptual flow is:

``` text
SQL
 ↓
Lexing
 ↓
Parsing
 ↓
Validation
 ↓
Access-path selection
 ├── B+ tree lookup
 └── Sequential scan
 ↓
Fetch matching records
 ↓
Apply predicate
 ↓
Apply projection
 ↓
Return result
```

## INSERT

``` sql
INSERT INTO users VALUES (1, 'Alice');
```

``` text
Parse
 ↓
Schema validation
 ↓
Type validation
 ↓
Create record
 ↓
Insert record
 ↓
Update index
 ↓
Dirty affected page
```

## UPDATE

``` sql
UPDATE users SET name = 'Bob' WHERE id = 1;
```

``` text
Parse
 ↓
Locate matching records
 ↓
Validate new values
 ↓
Modify records
 ↓
Maintain affected indexes
 ↓
Mark affected pages dirty
```

## DELETE

``` sql
DELETE FROM users WHERE id = 1;
```

``` text
Parse
 ↓
Locate matching records
 ↓
Remove records
 ↓
Update index structures
 ↓
Mark affected pages dirty
```

# Build Requirements

Required:

-   C++17-compatible compiler
-   CMake 3.16 or newer
-   Standard C++ library
-   A CMake-supported build system

On Windows, an MSYS2/UCRT64 GCC toolchain can be used.

Verify:

``` powershell
g++ --version
cmake --version
```

The compiler must support C++17 facilities including `std::variant`,
`std::visit`, and `std::shared_mutex`.

# Build Instructions

From the project root:

``` powershell
cmake -S . -B build
```

Then:

``` powershell
cmake --build build --parallel 8
```

If required, remove the existing build directory and configure again:

``` powershell
Remove-Item -Recurse -Force build
cmake -S . -B build
cmake --build build --parallel 8
```

# Running the CLI

After a successful build:

``` powershell
.uild\minidb_cli.exe
```

The CLI starts with:

``` text
MiniDB - C++17 Mini Database Engine
Type EXIT to quit.

MiniDB>
```

# Example Session

Create a table:

``` sql
CREATE TABLE users (id INT, name TEXT);
```

Insert records:

``` sql
INSERT INTO users VALUES (1, 'Alice');
INSERT INTO users VALUES (2, 'Bob');
```

Read them:

``` sql
SELECT * FROM users;
```

Filter:

``` sql
SELECT * FROM users WHERE id = 2;
```

Update:

``` sql
UPDATE users SET name = 'Charlie' WHERE id = 1;
```

Delete:

``` sql
DELETE FROM users WHERE id = 2;
```

Exit:

``` text
EXIT
```

# Testing

Build the project and run:

``` powershell
ctest --test-dir build --output-on-failure
```

The direct test executable can also be run when generated:

``` powershell
.uild\minidb_tests.exe
```

The test suite should cover the implemented database behavior, including
table creation, CRUD operations, predicates, type validation, indexing,
storage, buffering, persistence, and concurrency-related behavior where
applicable.

A successful CTest run reports:

``` text
100% tests passed
```

# Concurrency Model

The engine uses reader-writer synchronization:

``` text
                    std::shared_mutex
                           |
              +------------+------------+
              |                         |
        Shared Readers            Exclusive Writer
        shared_lock               unique_lock
              |                         |
           Read state               Modify state
```

The use of RAII lock guards means the lock is automatically released
when the guard leaves scope.

This reduces the chance of leaked locks caused by early returns or
exceptions.

# Error Handling

The engine uses validation and exception-based error handling for
invalid commands and runtime failures.

Examples include:

-   malformed SQL;
-   unknown tables;
-   unknown columns;
-   invalid value types;
-   invalid operators;
-   invalid database operations;
-   storage failures;
-   and other runtime errors.

Errors are surfaced rather than silently ignored so that invalid
operations do not proceed into the storage layer.

# Complexity

Typical target characteristics are:

  -----------------------------------------------------------------------
  Operation                                                    Complexity
  ------------------------------ ----------------------------------------
  Sequential table scan                                            `O(N)`

  B+ tree point lookup                                         `O(log N)`

  B+ tree range traversal                                  `O(log N + K)`

  Hash/LRU bookkeeping            Approximately `O(1)` where supported by
                                                the underlying containers

  Page fetch on cache hit                            Approximately `O(1)`

  Page fetch on cache miss                         Depends on storage I/O
  -----------------------------------------------------------------------

Where `N` is the number of indexed records and `K` is the number of
records returned by a range traversal.

Actual performance depends on the workload, storage device, cache size,
tree fanout, data distribution, and implementation details.

# Design Decisions

## Separation of Concerns

Parsing, query execution, table management, indexing, buffering, and
physical storage are separate responsibilities.

``` text
Parser
  ≠
Executor
  ≠
Table
  ≠
Index
  ≠
Buffer Pool
  ≠
Storage
```

This makes each subsystem easier to reason about and extend.

## Type Safety with C++17

`std::variant` provides an explicit set of supported value alternatives.

This avoids representing database values as untyped memory and makes
type-dependent operations visible in the implementation.

## Buffering Separate from Storage

The storage manager answers:

> How is a page read from or written to disk?

The buffer pool answers:

> Which pages should currently remain in memory?

This separation allows page replacement policies to evolve without
changing the low-level file interface.

## Indexing Separate from SQL Parsing

The parser describes **what** the user requested.

The execution layer determines **how** the request should be fulfilled.

This means the parser does not need to know whether a query uses a B+
tree or a sequential scan.

## RAII-Based Resource Management

C++ object lifetime is used to manage locks and other scoped resources
where appropriate. This keeps cleanup deterministic and reduces manual
resource-management errors.

# Limitations

This project is a compact database engine implementation rather than a
production DBMS.

It does not attempt to provide complete SQL standard compatibility or
every production database feature.

Depending on the current implementation, advanced features such as:

-   crash recovery;
-   write-ahead logging;
-   full transaction isolation;
-   distributed replication;
-   authentication;
-   cost-based query optimization;
-   advanced join algorithms;
-   and full SQL standard compliance

are outside the current scope.

The implementation focuses on database fundamentals:

-   SQL-like parsing;
-   typed relational data;
-   query execution;
-   B+ tree indexing;
-   page-oriented storage;
-   buffer management;
-   persistence;
-   and reader-writer synchronization.

# Future Extensions

Possible extensions include:

1.  **Transactions**
    -   `BEGIN`
    -   `COMMIT`
    -   `ROLLBACK`
2.  **Write-Ahead Logging**
    -   Durable operation logging
    -   Crash recovery
3.  **Query Planner**
    -   Access-path selection
    -   Cost-based optimization
4.  **Joins**
    -   Nested-loop joins
    -   Hash joins
    -   Indexed joins
5.  **Aggregation**
    -   `COUNT`
    -   `SUM`
    -   `AVG`
    -   `MIN`
    -   `MAX`
6.  **Advanced Indexing**
    -   Composite indexes
    -   Multiple secondary indexes
    -   Improved range-query support
7.  **Recovery**
    -   Checkpointing
    -   Log replay
    -   Failure recovery

# Summary

Mini Database Engine combines several database-system concepts in one
C++17 implementation:

``` text
             SQL / CLI
                 |
                 v
        +----------------+
        | Lexer / Parser |
        +--------+-------+
                 |
                 v
        +----------------+
        | Query Executor |
        +-------+--------+
                |
        +-------+-------+
        |               |
        v               v
   Table / Schema    B+ Tree
        |               |
        +-------+-------+
                |
                v
          Buffer Pool
                |
                v
          4 KB Pages
                |
                v
             Storage
                |
                v
              Disk
```

The main architectural principles are:

-   modular database components;
-   type-safe values;
-   SQL-like query processing;
-   B+ tree indexed access;
-   fixed-size physical pages;
-   LRU buffer management;
-   persistent storage;
-   reader-writer synchronization;
-   and clear separation between logical database operations and
    physical storage.
