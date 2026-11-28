# MiniDB --- A Mini Database Engine in C++17

> A compact, educational relational database engine built from the
> ground up in C++17. MiniDB demonstrates how a SQL-facing database can
> parse commands, manage tables and records, organize fixed-size pages,
> cache pages in memory, persist data to disk, and maintain a B+ Tree indexing module.

------------------------------------------------------------------------

## Table of Contents

1. [Project Overview](#1-project-overview)
2. [Goals and Learning Outcomes](#2-goals-and-learning-outcomes)
3. [Technology Stack](#3-technology-stack)
4. [High-Level System Architecture](#4-high-level-system-architecture)
5. [Query Execution Architecture](#5-query-execution-architecture)
6. [Key Features](#6-key-features)
7. [Data Flow by Operation](#7-data-flow-by-operation)
8. [Project Directory Structure](#8-project-directory-structure)
9. [Supported SQL and Examples](#9-supported-sql-and-examples)
10. [Build and Setup --- Windows](#10-build-and-setup--windows)
11. [Run MiniDB](#11-run-minidb)
12. [Verify the Complete Database](#12-verify-the-complete-database)
13. [Test Each Component Individually](#13-test-each-component-individually)
14. [Test Coverage and Verified Results](#14-test-coverage-and-verified-results)
15. [Current Limitations and Scope](#15-current-limitations-and-scope)
16. [Troubleshooting](#16-troubleshooting)
17. [Future Improvements](#17-future-improvements)

------------------------------------------------------------------------

## 1. Project Overview

MiniDB is a small database application built in **C++17**. It lets a user work with structured data by typing SQL commands in a command-line window. A user can create a table, add records, view records, change existing values, and delete records. For example, a table named `Students` can store each student's roll number, name, and department.

The project goes beyond simply accepting SQL commands. It also demonstrates how a database stores information and makes it available again. When a record is added, MiniDB converts its values into a format that can be stored in a file. The records are organized into fixed-size **4 KB pages**. A memory cache keeps recently used pages available so the system does not need to read the same page from the disk file every time. Table definitions are saved separately so that the database can restore its tables when it is opened again.

The project also includes a **B+ Tree Indexing Module** that supports ordered key searches, range searches, and key-to-RID mapping. It is implemented and tested as a separate component; it is not currently integrated with SQL query execution, so normal SQL queries do not use it to locate records.

In simple terms, MiniDB demonstrates three important parts of a database: accepting and processing SQL commands, organizing records in memory and on disk, and saving enough information to reopen the database later.

### At a glance

| Item | Implementation |
|---|---|
| Project | MiniDB --- Mini Database Engine |
| Language | C++17 |
| Build system | CMake |
| Compiler used during development | GCC via MSYS2 UCRT64 |
| Interface | Interactive command-line SQL interface |
| Storage model | Fixed-size pages and slotted records |
| Page size | 4,096 bytes |
| Buffer replacement | LRU (Least Recently Used) |
| Index structure | B+ Tree Indexing Module (not yet integrated with SQL execution) |
| Persistent metadata | Separate binary catalog file |
| Automated tests | CTest |
| Verified test executables | 6 |
| Verified individual test cases | 64 |

------------------------------------------------------------------------

## 2. Goals and Learning Outcomes

The main goal of MiniDB was to understand what happens behind a database when a user runs a query. A database is not just a place where information is stored; it must also understand the user's request, check that the data is valid, decide where records should be stored, retrieve the required records, and preserve the information for later use.

Through this project, the key learning outcomes were:

1. **Working with SQL commands:** Understand how commands such as `CREATE`, `INSERT`, `SELECT`, `UPDATE`, and `DELETE` are accepted and carried out by a database application.
2. **Organizing data into tables:** Define columns and data types, check inserted values against the table structure, and work with complete records.
3. **Understanding how databases store records:** Learn how rows are converted into a storable format and grouped into fixed-size pages instead of writing every row as an unrelated item.
4. **Understanding memory and disk usage:** Learn why databases keep some recently used data in memory and how an LRU policy chooses which cached page can be replaced.
5. **Saving and restoring information:** Separate the actual record data from table information, save both to files, and restore the tables after a normal restart.
6. **Learning indexing concepts:** Implement and test a B+ Tree for ordered key lookup and range search, while keeping clear that it is not yet connected to SQL queries.
7. **Testing beyond basic examples:** Check individual components, invalid inputs, repeated operations, larger data sets, and reopening the database to verify that stored information remains available.

------------------------------------------------------------------------

## 3. Technology Stack

  -----------------------------------------------------------------------
  Technology                          Role
  ----------------------------------- -----------------------------------
  C++17                               Core implementation

  STL                                 `vector`, `map`, `variant`,
                                      `unique_ptr`, `optional`,
                                      `filesystem`, streams, mutexes,
                                      algorithms

  CMake                               Project configuration and build
                                      generation

  GCC / MinGW-w64                     C++ compiler on the development
                                      Windows environment

  MSYS2 UCRT64                        Windows GCC toolchain environment
                                      used during development

  CTest                               Test registration and execution

  Windows CMD                         Development and test command
                                      workflow
  -----------------------------------------------------------------------

No external database server or third-party database library is required.

------------------------------------------------------------------------

## 4. High-Level System Architecture

MiniDB follows a layered architecture. SQL statements move from the command-line interface through parsing, command handling, and query execution. The table layer works with the storage components to manage records and persist them in the database file. The B+ Tree Indexing Module is included as a separate component; it is not currently connected to SQL query execution.

```mermaid
flowchart TD
    CLI["User / Command-Line Interface"] --> PARSER["Lexer and Parser"]
    PARSER --> COMMAND["Command Validation and Dispatch"]
    COMMAND --> QUERY["Query Execution"]
    QUERY --> TABLE["Table and Schema Manager"]
    TABLE --> STORAGE["Storage Manager"]
    STORAGE --> BUFFER["Buffer Pool Manager\nLRU Page Replacement"]
    BUFFER --> DISK["Disk Manager"]
    DISK --> FILE[("Database File\n4 KB Pages")]

    BTREE["B+ Tree Indexing Module\nStandalone Component"]

    classDef main fill:#e8f1ff,stroke:#2457a7,color:#102a4c,stroke-width:1.5px;
    classDef storage fill:#dcecff,stroke:#2457a7,color:#102a4c,stroke-width:1.5px;
    classDef separate fill:#f1f4f8,stroke:#64748b,color:#243247,stroke-dasharray:5 4;
    class CLI,PARSER,COMMAND,QUERY,TABLE main;
    class STORAGE,BUFFER,DISK,FILE storage;
    class BTREE separate;
```

### Layer responsibilities

| Layer / component | Responsibility |
|---|---|
| User and CLI | Accept SQL statements and display query results or operation status |
| SQL processing | Tokenize and parse supported SQL statements into structured commands |
| Command handling | Validate and route each command to the appropriate database operation |
| Table and schema management | Manage tables, columns, data types, rows, and CRUD operations |
| Storage manager | Convert rows into bytes, place them in 4 KB pages, and track record locations using RIDs |
| Buffer pool manager | Keep selected pages in memory and use LRU to choose an eligible page for replacement |
| Disk manager | Read and write fixed-size pages in the database data file |
| B+ Tree Indexing Module | Provide ordered key search, range search, and key-to-RID mapping; currently implemented separately from SQL query execution |

**How to read the architecture:** The main data path moves from the CLI and SQL-processing layers to table management, then through the storage manager, buffer pool, and disk manager before reaching the database file. The B+ Tree Indexing Module is shown separately to indicate that it is implemented and tested independently; the SQL query executor does not currently use it to locate records.

------------------------------------------------------------------------

## 5. Query Execution Architecture

MiniDB does not build a separate Abstract Syntax Tree (AST). The parser
directly creates one of the command structures declared in `parser.hpp`.
Those command structures are held by a `std::variant` alias named
`Command`.

The database dispatches the command using `std::visit` and compile-time
type selection (`if constexpr`).

``` mermaid
flowchart TD
    SQL["SQL text"] --> TOK["Tokenizer"]
    TOK --> PARSE["parseCommand()"]
    PARSE --> VAR["Command variant"]
    VAR --> VISIT["std::visit()"]
    VISIT --> CREATE["CreateTableCommand"]
    VISIT --> INSERT["InsertCommand"]
    VISIT --> SELECT["SelectCommand"]
    VISIT --> UPDATE["UpdateCommand"]
    VISIT --> DELETE["DeleteCommand"]
    CREATE --> DB["Database command handler"]
    INSERT --> DB
    SELECT --> DB
    UPDATE --> DB
    DELETE --> DB
    DB --> RESULT["Status message or formatted query result"]
```

### Why use `std::variant` and `std::visit`?

-   Each SQL command has a dedicated C++ structure.
-   The `Command` variant can hold exactly one supported command
    alternative at a time.
-   `std::visit` dispatches to the matching command handler.
-   The compiler can check that the visitor handles the variant
    alternatives.
-   This avoids representing commands as loosely structured strings
    after parsing.

### Command structures

  -----------------------------------------------------------------------
  Command structure                   Data represented
  ----------------------------------- -----------------------------------
  `CreateTableCommand`                Table name and column definitions

  `InsertCommand`                     Target table and row values

  `SelectCommand`                     Target table, projection, optional
                                      condition

  `UpdateCommand`                     Target table, target column, new
                                      value, optional condition

  `DeleteCommand`                     Target table and optional condition
  -----------------------------------------------------------------------

------------------------------------------------------------------------


## 6. Key Features

This section describes the main database capabilities implemented in
MiniDB. The diagrams focus on how the features work conceptually, while
the explanations connect them to the actual C++ implementation.

### 6.1 Physical Storage and 4 KB Page Layout

MiniDB stores records in fixed-size pages rather than treating every
row as an unrelated disk operation. Each page is **4,096 bytes**.
A page header stores basic page information, a slot directory tracks
where records are located, and serialized record data occupies the
remaining space.

```mermaid
flowchart TB
    subgraph PAGE["ONE DATABASE PAGE · 4,096 BYTES"]
        direction TB
        HEADER("PAGE HEADER<br/>12 bytes")
        SLOTS("SLOT DIRECTORY<br/>4 bytes per record slot")
        FREE("FREE SPACE<br/>Available space between directory and records")
        DATA("RECORD DATA<br/>Serialized rows grow from the end of the page")
        HEADER --> SLOTS --> FREE --> DATA
    end

    PAGE --> RID("RECORD IDENTIFIER · RID")
    RID --> PAGEID("Page ID")
    RID --> SLOTID("Slot ID")

    classDef pagePart fill:#062b4d,stroke:#0b4f78,color:#8ecbff,stroke-width:1.5px;
    classDef freePart fill:#001b2e,stroke:#0b4f78,color:#8ecbff,stroke-width:1.5px,stroke-dasharray:4 3;
    classDef ridPart fill:#062b4d,stroke:#0b4f78,color:#8ecbff,stroke-width:1.5px;
    class HEADER,SLOTS,DATA pagePart;
    class FREE freePart;
    class RID,PAGEID,SLOTID ridPart;
    style PAGE fill:#000000,stroke:#0b4f78,stroke-width:1.2px,color:#8ecbff;
    linkStyle default stroke:#a6a6a6,stroke-width:1.4px;
```

The slot directory allows records of different sizes to be located
without assuming that every row has the same length. When a row is
inserted, MiniDB converts its values into bytes and stores the serialized
record in a page. The resulting **RID (Record ID)** identifies both the
page and the slot containing that record. The table layer retains this
RID so the record can be accessed later.

The storage manager organizes records into pages, while the disk manager
reads and writes complete fixed-size pages in `minidb.db`. This keeps
the logical concept of a row separate from its physical location in
the database file.

**Main benefits of page-based storage**

- Groups multiple records into a consistent storage unit.
- Provides a predictable page size for disk reads and writes.
- Uses slot entries to locate records within a page.
- Allows the buffer pool to cache and manage pages rather than individual
  fields or values.

### 6.2 Custom LRU Buffer Pool Manager

The buffer pool is a limited in-memory cache for database pages. It
reduces repeated disk reads by keeping recently accessed pages in
memory. MiniDB uses **LRU (Least Recently Used)** to choose an eligible
page for replacement when the cache is full.

```mermaid
flowchart TB
    A(["Request a page"]) --> B["Check the buffer pool"]
    B --> C{"Page already cached?"}
    C -- "Yes — cache hit" --> D["Pin and reuse cached page"]
    C -- "No — cache miss" --> E["Find a free frame"]
    E --> F{"Free frame available?"}
    F -- Yes --> I["Read requested page from disk"]
    F -- No --> G["Choose least-recently-used<br/>unpinned page"]
    G --> H{"Victim page is dirty?"}
    H -- Yes --> J["Write victim page to disk"]
    H -- No --> I
    J --> I
    I --> K["Load page into selected frame"]
    K --> D
    D --> L["Use page, then unpin it"]
    L --> M(["Frame becomes eligible<br/>for replacement"])
```

The buffer pool tracks whether a page is currently in use. A pinned page
is protected from eviction until it is unpinned. If a page is modified,
it is marked **dirty**; a dirty page is written back to disk before its
frame is reused or when the buffer pool is flushed. The implementation
also uses `PageGuard` to manage page access and release resources safely.

**Important terms**

- **Cache hit:** The requested page is already present in memory.
- **Cache miss:** The requested page must be loaded from disk.
- **Pin / unpin:** Temporarily protects a page while an operation uses it.
- **Dirty page:** A page whose in-memory contents have been modified and
  must be written back to disk.
- **LRU victim:** The least recently used page that is eligible for
  replacement; pinned pages cannot be selected.

### 6.3 B+ Tree Data Structure

MiniDB includes a **B+ Tree Indexing Module** that maps integer keys to record identifiers. The module supports ordered-key search and range search, but it is not currently integrated with SQL query execution.
A B+ Tree keeps keys in sorted order. Internal nodes contain separator
keys and child pointers that guide a search, while leaf nodes contain
the actual key-to-RID entries. The leaf nodes are linked, allowing a
range search to continue through consecutive keys without returning to
the root for every entry.

```text
                         Internal Node
                         +------------+
                         |  20 |  40  |
                         +--+-----+---+
                            /     |    \
                           /      |     \
                          v       v      v

                       Leaf Nodes (sorted entries)

                  +---------+ +---------+ +---------+
                  | 10  15  | | 20  30  | | 40  50  |
                  +---------+ +---------+ +---------+
                       |           |           |
                       +---------->+---------->+
                           Linked Leaves
```

**Internal node:** Stores separator keys and child pointers. During a
search, the separator keys determine which child should be followed.

**Leaf node:** Stores sorted keys and their associated record IDs.
Leaf nodes are connected in key order to support range traversal.

**Supported operations**

| Operation | Description |
|---|---|
| `insert(key, rid)` | Inserts a key and its RID; an existing key's RID is updated |
| `search(key)` | Finds the RID associated with an exact key |
| `rangeSearch(start, end)` | Returns record IDs for keys within the requested range |
| `remove(key)` | Removes a key |
| `contains(key)` | Checks whether a key exists |
| `size()` | Returns the number of keys |
| `clear()` | Removes all entries |

**Time complexity**

| Operation | Complexity |
|---|---:|
| Search | `O(log N)` |
| Insert | `O(log N)` |
| Range search | `O(log N + K)` |
| Delete | `O(N + N log N)` in the current rebuilding implementation |

Here, `N` is the number of indexed keys and `K` is the number of results
returned by a range search. The current `remove()` implementation
rebuilds the tree from the remaining entries rather than performing
local node redistribution and merging.

<blockquote>
**Important scope note:** The B+ Tree is implemented and tested as an
independent data structure. It is **not currently integrated with the
SQL query executor**, so SQL `SELECT`, `UPDATE`, and `DELETE` do not use
it to avoid scanning table records. Connecting persistent indexes to
SQL operations is a future improvement.
</blockquote>

### 6.4 SQL-Like Query Pipeline and Type Safety

MiniDB accepts a supported subset of SQL and converts each statement
into a structured command before carrying out the requested operation.

```mermaid
flowchart TB
    A("SQL Statement") --> B("Lexer / Tokenizer")
    B --> C("Token Stream")
    C --> D("SQL Parser")
    D --> E("Structured Command")
    E --> F("Command Handling")
    F --> G("Table &amp; Schema Validation")
    G --> H("Database Operation")

    subgraph OPS["SUPPORTED OPERATIONS"]
        direction LR
        I("INSERT")
        J("SELECT")
        K("UPDATE / DELETE")
    end

    H --> I
    H --> J
    H --> K
    I --> L("Storage Manager")
    J --> L
    K --> L
    L --> M("Operation Status / Query Result")

    classDef process fill:#062b4d,stroke:#0b4f78,color:#8ecbff,stroke-width:1.5px;
    classDef decision fill:#001b2e,stroke:#0b4f78,color:#8ecbff,stroke-width:1.5px,stroke-dasharray:4 3;
    classDef output fill:#062b4d,stroke:#0b4f78,color:#8ecbff,stroke-width:1.5px;
    class A,B,C,D,E,F,G,H,I,J,K,L,M process;
    class M output;
    style OPS fill:#000000,stroke:#0b4f78,stroke-width:1.2px,color:#8ecbff;
    linkStyle default stroke:#a6a6a6,stroke-width:1.4px;
```

The supported commands are `CREATE TABLE`, `INSERT`, `SELECT`,
`UPDATE`, and `DELETE`. MiniDB supports the value types `INT`, `DOUBLE`,
`BOOL`, and `TEXT`.

The implementation uses C++17 `std::variant` to represent one of the
supported value types and `std::visit` to perform type-dependent
operations. This helps keep values explicit and allows the table layer
to validate inserted or updated data against the column definitions.

### 6.5 Synchronization and Shared-State Protection

MiniDB uses synchronization to protect selected shared operations.
The current implementation uses `std::mutex` in the database and
disk-management paths, together with page-level latches in the buffer
pool.

These mechanisms protect specific internal state and page operations
from overlapping access. However, the implementation does **not** use
`std::shared_mutex` or reader-writer locks, and it has not been
validated as a fully concurrent database system. For that reason, this
project should be described as having synchronization for selected
shared operations rather than claiming a complete reader-writer
concurrency model.

------------------------------------------------------------------------

## 7. Data Flow by Operation

This section follows what happens to the data during each supported SQL operation. It describes the user's action and the database work involved, rather than focusing on individual source-code functions.

### 7.1 CREATE TABLE

When the user creates a table, MiniDB reads the table name and its column definitions. It checks the definition and creates the table structure so later commands can refer to it. The table information is then saved in the catalog file. For example, creating a `Students` table with an integer `roll_no` and text `name` defines the structure that future inserted records must follow.

### 7.2 INSERT

When a user inserts a record, MiniDB first checks that the target table exists and that the number and types of the supplied values match the table definition. The values are then converted into a byte representation and placed into an available 4 KB page. Each stored record receives a Record ID (RID), which identifies its page and position within that page. The table keeps this reference so the record can be located for later reads, updates, or deletion. The catalog is updated so the table's record references can be restored after a normal restart.

### 7.3 SELECT

A `SELECT` statement tells MiniDB which table and columns to read, and may include a `WHERE` condition to filter the results. If the user requests `*`, all columns are selected. MiniDB reads the table's records, checks the condition when one is provided, and returns only the requested columns for matching rows. The result is displayed in the command-line interface along with the number of rows returned.

``` mermaid
flowchart TD
    SELECT["SELECT statement"] --> PARSE["Identify table, columns and optional condition"]
    PARSE --> TABLE["Find the requested table"]
    TABLE --> READ["Read the table's records"]
    READ --> FILTER{"Is a WHERE condition present?"}
    FILTER -- Yes --> APPLY["Keep records that match the condition"]
    FILTER -- No --> PROJECT["Choose the requested columns"]
    APPLY --> PROJECT
    PROJECT --> RESULT["Display matching rows and row count"]
```

The current SQL implementation reads records using the table's stored record identifiers and checks rows as needed. Although the project contains a B+ Tree, SQL queries do not currently use it as an index.

### 7.4 UPDATE

An `UPDATE` statement identifies the table, the column to change, the new value, and optionally a `WHERE` condition. MiniDB finds the records that match the condition, changes the requested value, and asks the storage component to write the updated record back to its existing location. The operation reports how many records were updated.

**Current storage constraint:** the updated record must fit within the space already allocated to that record. If the new serialized record is larger, the update is rejected.

### 7.5 DELETE

A `DELETE` statement identifies the target table and may include a condition. MiniDB finds the matching records, marks their storage slots as deleted, and removes their record references from the table's active list. It then reports how many records were deleted.

**Current storage constraint:** deleted record space is not compacted or reclaimed for reuse. The slot is marked as deleted, but the page is not reorganized.

## 8. Project Directory Structure

The source tree used during development is organized as follows. The
test directory contains the database tests and the component-specific
test files registered by the current CMake configuration.

``` text
MiniDatabaseEngine/
│
├── CMakeLists.txt
├── README.md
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
│   ├── test_main.cpp
│   ├── test_bptree.cpp
│   ├── test_buffer_pool.cpp
│   ├── test_disk_manager.cpp
│   ├── test_storage.cpp
│   └── test_stress.cpp
│
└── build/                 # Generated by CMake; do not commit
```

### Header/source mapping

  -----------------------------------------------------------------------
  Header                  Implementation          Responsibility
  ----------------------- ----------------------- -----------------------
  `database.hpp`          `database.cpp`          Database API, command
                                                  dispatch, catalog

  `parser.hpp`            `parser.cpp`            SQL command structures
                                                  and parser

  `table.hpp`             `table.cpp`             Schema, row validation,
                                                  table operations

  `storage.hpp`           `storage.cpp`           Record serialization
                                                  and heap pages

  `page.hpp`              `page.cpp`              Fixed-size page
                                                  abstraction

  `disk_manager.hpp`      `disk_manager.cpp`      Database file page I/O

  `buffer_pool.hpp`       `buffer_pool.cpp`       Page cache, pinning,
                                                  LRU, dirty pages

  `bptree.hpp`            `bptree.cpp`            Standalone B+ Tree
  -----------------------------------------------------------------------

------------------------------------------------------------------------

## 9. Supported SQL and Examples

Every SQL statement should be entered as a complete statement ending in
a semicolon when using the interactive CLI.

### 9.1 Create a table

``` sql
CREATE TABLE students (
    id INT,
    name TEXT,
    age INT,
    cgpa DOUBLE,
    active BOOL
);
```

### 9.2 Insert rows

``` sql
INSERT INTO students VALUES (101, 'Rahul', 21, 8.5, TRUE);
INSERT INTO students VALUES (102, 'Priya', 22, 9.1, TRUE);
INSERT INTO students VALUES (103, 'Arjun', 20, 7.8, FALSE);
```

### 9.3 Select all columns

``` sql
SELECT * FROM students;
```

### 9.4 Select chosen columns

``` sql
SELECT name, age FROM students;
```

### 9.5 Filter with WHERE

``` sql
SELECT * FROM students WHERE age = 21;
SELECT * FROM students WHERE cgpa > 8.5;
SELECT * FROM students WHERE active = TRUE;
SELECT * FROM students WHERE age >= 21;
SELECT * FROM students WHERE cgpa < 9.0;
```

The implemented comparison path includes equality and ordered
comparisons. Use the comparison operators demonstrated by the parser and
examples: `=`, `<`, `<=`, `>`, `>=`.

### 9.6 Update a row

``` sql
UPDATE students SET age = 22 WHERE id = 101;
```

### 9.7 Delete a row

``` sql
DELETE FROM students WHERE id = 103;
```

### 9.8 Verify changes

``` sql
SELECT * FROM students;
SELECT * FROM students WHERE id = 101;
```

### SQL scope

The current parser supports the command forms implemented above. It is
not a full SQL implementation. Features such as joins, aggregates,
`ORDER BY`, `GROUP BY`, transactions, indexes in query planning, and
`SHOW TABLES` are outside the current implemented scope.

------------------------------------------------------------------------

## 10. Build and Setup --- Windows

The following steps reflect the Windows CMD + MSYS2 UCRT64 + MinGW
Makefiles workflow used to build and test this project.

### 10.1 Install prerequisites

Install:

1.  **Git** --- to clone the repository.
2.  **CMake** --- version 3.16 or newer is required by the project
    configuration.
3.  **MSYS2** --- for the MinGW-w64 UCRT64 compiler and build tools.

Inside the MSYS2 UCRT64 terminal, install the compiler and Make:

``` bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-make
```

Make sure the following directory is available in the Windows `PATH`:

``` text
C:\msys64\ucrt64\bin
```

Open a **new Windows CMD** window after changing `PATH`.

### 10.2 Verify installations

In CMD:

``` cmd
g++ --version
mingw32-make --version
cmake --version
```

The development environment used for the verified run included GCC
16.1.0 and CMake 4.4.4. Other compatible recent versions should work.

If `g++` is not recognized, check that `C:\msys64\ucrt64\bin` is in
`PATH`, or invoke the compiler using its full path.

### 10.3 Clone the repository

Replace the placeholder with the actual repository URL:

``` cmd
git clone <YOUR_REPOSITORY_URL>
cd MiniDatabaseEngine
```

If the project is already downloaded, open CMD in the project root
instead.

### 10.4 Configure the project

From the project root:

``` cmd
cmake -S . -B build -G "MinGW Makefiles"
```

This creates the `build` directory and generates MinGW Makefiles.

If you change generators, use a fresh build directory or remove the old
`build` directory first. CMake does not allow an existing build
directory to be reconfigured with a different generator.

### 10.5 Compile the project

``` cmd
cmake --build build --parallel
```

The build produces the MiniDB executable and test executables in the
build directory.

### 10.6 Expected executable

``` text
build\minidb.exe
```

------------------------------------------------------------------------

## 11. Run MiniDB

From the project root:

``` cmd
build\minidb.exe
```

You should see the MiniDB welcome message and prompt.

Example interactive session:

``` text
MiniDB> CREATE TABLE students (id INT, name TEXT, age INT);
Table created successfully.

MiniDB> INSERT INTO students VALUES (1, 'Asha', 20);
Record inserted successfully.

MiniDB> SELECT * FROM students;
id | name | age
------------------------------
1 | Asha | 20
1 row(s) returned.

MiniDB> EXIT
Database closed successfully.
```

The exact spacing of formatted output may vary with the current result
formatter.

### Verify persistence manually

1.  Start MiniDB.
2.  Create a table and insert a record.
3.  Run `EXIT` so the database flushes and closes.
4.  Start MiniDB again using the same working directory.
5.  Run `SELECT * FROM students;`.
6.  Confirm the previous record is returned.

The database file and catalog must remain in the same location between
runs. The CLI uses the relative path `minidb.db`, so the working
directory matters.

------------------------------------------------------------------------

## 12. Verify the Complete Database

This section provides a manual end-to-end check of the SQL layer and
persistence.

### Step 1 --- Start MiniDB

``` cmd
build\minidb.exe
```

### Step 2 --- Create a table

``` sql
CREATE TABLE employees (id INT, name TEXT, salary DOUBLE, active BOOL);
```

Expected: a successful table-created message.

### Step 3 --- Insert records

``` sql
INSERT INTO employees VALUES (101, 'Rahul', 65000.0, TRUE);
INSERT INTO employees VALUES (102, 'Priya', 55000.75, TRUE);
INSERT INTO employees VALUES (103, 'Amit', 35000.0, FALSE);
```

Expected: successful insert messages.

### Step 4 --- Retrieve all records

``` sql
SELECT * FROM employees;
```

Expected: three records.

### Step 5 --- Test projection

``` sql
SELECT name, salary FROM employees;
```

Expected: only the requested columns.

### Step 6 --- Test filtering

``` sql
SELECT * FROM employees WHERE salary > 40000;
```

Expected: Rahul and Priya.

### Step 7 --- Test UPDATE

``` sql
UPDATE employees SET salary = 70000.0 WHERE id = 101;
SELECT * FROM employees WHERE id = 101;
```

Expected: Rahul's salary is updated to `70000.0`.

### Step 8 --- Test DELETE

``` sql
DELETE FROM employees WHERE id = 103;
SELECT * FROM employees;
```

Expected: Amit is no longer returned.

### Step 9 --- Close cleanly

``` text
EXIT
```

### Step 10 --- Reopen and verify persistence

``` cmd
build\minidb.exe
```

Then:

``` sql
SELECT * FROM employees;
```

Expected: the remaining records and Rahul's updated salary are still
present.

------------------------------------------------------------------------

## 13. Test Each Component Individually

MiniDB uses CTest to register separate test executables. Run these
commands from the project root after a successful build.

### 13.1 Database / SQL tests

``` cmd
ctest --test-dir build -R MiniDBTests --output-on-failure
```

This suite covers the database-level behavior, including table creation,
inserts, projections, conditions, updates, deletes, invalid operations,
persistence, and the B+ Tree checks included in the main database test
executable.

### 13.2 B+ Tree tests

``` cmd
ctest --test-dir build -R BPlusTreeTests --output-on-failure
```

The dedicated B+ Tree suite contains 8 tests:

1.  Empty tree
2.  Insertion and search
3.  Duplicate keys
4.  Range search
5.  Deletion
6.  Clear
7.  Large dataset (1,000 keys)
8.  Reverse-order insertion

### 13.3 Buffer Pool tests

``` cmd
ctest --test-dir build -R BufferPoolTests --output-on-failure
```

The dedicated Buffer Pool suite contains 10 tests:

1.  Pool initialization
2.  Invalid pool size
3.  New page creation
4.  Fetch existing page
5.  Invalid page fetch
6.  Buffer pool capacity
7.  LRU replacement
8.  Delete pinned/unpinned page
9.  Dirty page flush
10. PageGuard move semantics

### 13.4 Disk Manager tests

``` cmd
ctest --test-dir build -R DiskManagerTests --output-on-failure
```

The dedicated Disk Manager suite contains 10 tests:

1.  Disk Manager initialization
2.  Invalid empty file path
3.  Page allocation
4.  Zero-initialized page
5.  Write/read
6.  Read invalid page
7.  Write unallocated page
8.  Persistence after reopening
9.  Multiple pages with independent data
10. Invalid file alignment

### 13.5 Storage Manager tests

``` cmd
ctest --test-dir build -R StorageManagerTests --output-on-failure
```

The dedicated Storage Manager suite contains 12 tests:

1.  Storage Manager initialization
2.  Insert record
3.  Read record
4.  Serialization of supported data types
5.  Update record
6.  Rejection of a larger replacement record
7.  Delete record
8.  Scan records
9.  Invalid RIDs
10. Multiple heap-page allocation
11. Persistence after reopening
12. Flush and buffer-pool integration

### 13.6 Stress tests

``` cmd
ctest --test-dir build -R StressTests --output-on-failure
```

The stress suite contains 12 tests:

1.  Insert 1,000 records
2.  Insert 10,000 records
3.  Read records at different positions
4.  Repeated UPDATE operations
5.  Repeated DELETE operations
6.  Empty string values
7.  Long string values
8.  Multiple database reopen cycles
9.  Persistence of a large dataset
10. Repeated operations with a small buffer pool
11. Invalid SQL statements
12. Mixed INSERT/UPDATE/DELETE operations

The 10,000-record test validates a larger insertion workload. It is a
functional stress test, not a formal throughput benchmark.

------------------------------------------------------------------------



## 14. Test Coverage and Verified Results

The project has six CTest test executables covering the database and its main components. The individual commands and explanations in the previous section let you run each group separately.

| Test area | What it checks |
|---|---|
| Database / SQL | Creating tables, inserting and retrieving records, filtering, updating, deleting, invalid operations, and persistence |
| B+ Tree | Key insertion, exact search, duplicate keys, range search, deletion, and larger insertion sequences |
| Buffer Pool | Page fetching, capacity limits, LRU replacement, dirty-page writing, and page-guard behavior |
| Disk Manager | Page allocation, reading and writing pages, invalid page requests, and data remaining available after reopening |
| Storage Manager | Record insertion, reading, serialization, updating, deletion, scans, multiple pages, and persistence |
| Stress tests | Larger record sets, repeated updates and deletes, mixed operations, small-buffer-pool workloads, and repeated reopen cycles |

During development, the reported test run completed all six test executables successfully: **64 individual test cases across the six suites**. Test duration depends on the computer and build configuration. These tests cover the implemented scenarios; they do not prove crash recovery, full SQL compatibility, or production-scale performance.

## 15. Current Limitations and Scope

Being clear about limitations is important when presenting the project.

1.  **SQL subset:** MiniDB implements a small set of SQL statements, not
    the full SQL standard.
2.  **No joins or aggregation:** Joins, `GROUP BY`, aggregate functions,
    and `ORDER BY` are not part of the current parser/executor.
3.  **No transaction manager:** There is no `BEGIN`, `COMMIT`, or
    `ROLLBACK` implementation.
4.  **No WAL or crash recovery:** Normal flush/close/reopen persistence
    is tested, but there is no write-ahead log or recovery protocol for
    abrupt process or machine failure.
5.  **No SQL index integration:** The B+ Tree is standalone and is not
    used by the SQL query executor.
6.  **B+ Tree deletion strategy:** Deletion currently rebuilds the tree
    from the remaining entries rather than performing local
    redistribution and merge operations.
7.  **Record update size:** A replacement serialized record must fit in
    the original record allocation. Larger updates are rejected.
8.  **Deleted record space:** Deletion marks the slot as empty but does
    not compact the page or reclaim the old record bytes.
9.  **No full concurrency model:** Mutexes and page latches protect
    specific internal operations, but the project has not been validated
    as a fully concurrent database system.
10. **No formal performance claims:** Stress tests validate correctness
    at the tested sizes; they do not establish production performance or
    scalability.

These limitations are useful future-work directions and should be
described accurately in technical discussions.

------------------------------------------------------------------------

## 16. Troubleshooting

### `cmake` is not recognized

-   Verify CMake is installed.
-   Add the CMake `bin` directory to Windows `PATH`.
-   Open a new CMD window.

### `g++` is not recognized

-   Verify MSYS2 UCRT64 GCC is installed.
-   Add `C:\msys64\ucrt64\bin` to `PATH`.
-   Run `g++ --version`.

### CMake cannot find MinGW Makefiles

Verify that `mingw32-make` is installed and visible in `PATH`. Then
configure again:

``` cmd
cmake -S . -B build -G "MinGW Makefiles"
```

### Generator mismatch

If CMake reports that the build directory was generated with another
generator, remove the generated build directory and configure again:

``` cmd
rmdir /s /q build
cmake -S . -B build -G "MinGW Makefiles"
```

Only remove `build`; do not remove source files or database files unless
you intend to delete them.

### Test executable or test name is not found

Reconfigure and rebuild:

``` cmd
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build --parallel
ctest --test-dir build -N
```

Check the registered test names before using `ctest -R`.

### SQL returns an error

-   Check table and column names.
-   Check that the number of inserted values matches the schema.
-   Check that each value has the expected type.
-   Check the `WHERE` column and literal type.
-   Use a supported SQL statement and comparison operator.
-   End the statement with a semicolon in the interactive workflow.

### Data does not appear after reopening

-   Exit using `EXIT` or `QUIT` so the application can flush.
-   Reopen MiniDB from the same working directory.
-   Confirm both `minidb.db` and `minidb.db.catalog` are present.
-   Do not delete or move one of the two files independently.

------------------------------------------------------------------------



## 17. Future Improvements

Potential next milestones include:

1.  Implement free-space reclamation and page compaction after record
    deletion.
2.  Support updates that grow beyond the original record allocation,
    potentially by relocating records and updating RIDs.
3.  Implement local B+ Tree deletion using redistribution and merge
    operations.
4.  Integrate B+ Tree indexes with table inserts, updates, deletes, and
    query execution.
5.  Add a query planner that can choose between a table scan and an
    index lookup.
6.  Add transaction boundaries and rollback support.
7.  Introduce a write-ahead log and crash-recovery protocol.
8.  Expand SQL support with joins, ordering, aggregates, and more
    predicates.
9.  Add concurrency tests and define transaction/isolation behavior.
10. Add benchmarks for insert, lookup, range scan, update, delete, and
    buffer-pool hit rates.
11. Add sanitizers and static analysis to catch memory and
    undefined-behavior issues.
12. Add more catalog-corruption and database-file-corruption tests.

------------------------------------------------------------------------

## Closing

MiniDB demonstrates the major building blocks of a database engine in a
compact C++17 codebase: SQL command parsing, logical table operations,
record serialization, slotted pages, page caching, LRU replacement,
disk-page I/O, metadata persistence, and an ordered B+ Tree.

The project is intentionally educational and modular. Its test suites
provide a repeatable way to validate the implemented behavior, while its
documented limitations make the next engineering steps explicit.
