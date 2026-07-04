# B+ Tree HRM — Disk-Based Human Resources Manager

![Language](https://img.shields.io/badge/Language-C11-blue)
![Course](https://img.shields.io/badge/Course-Data%20Structures%20II-purple)
![Data Structure](https://img.shields.io/badge/Data%20Structure-Disk--Based%20B%2B%20Tree-orange)
![Storage](https://img.shields.io/badge/Storage-Binary%20Persistence-teal)
![Dependencies](https://img.shields.io/badge/Dependencies-Zero%20External%20Libs-brightgreen)

A disk-backed **Human Resources Management (HRM)** system implemented from scratch in **pure C11** as an academic project for **Data Structures II** (*Estrutura de Dados II* — Class 3704.1, Group 14). Built with zero external database or indexing libraries, it implements a generic on-disk **B+ Tree** indexing engine, sequential range queries across linked leaf pages, full underflow rebalancing (redistribution and concatenation), and strict compiler/sanitizer checks (`-Wall -Werror -Wextra -Wshadow` with ASan, UBSan, and LeakSanitizer).

**Authors:**
- Dennis Francisco Guimarães de Oliveira Baracho
- Heitor Santos Maia
- Lucas Rebouças Almeida
- Marcos Vinícius Pimentel Gomes

---

## Demo

![B+ Tree HRM Demo](demo.gif)

---

## Highlights & Engineering Features

- **Generic Disk-Based B+ Tree Engine (`Bplus.h` / `Bplus.c`):** Decoupled from the HR domain via generic `void *` keys and records (`keySize`, `recordSize`), comparator callbacks (`compareKeys`), and printer callbacks.
- **Direct Binary Disk Persistence (`employees.hrm`):** Stores tree metadata (`BPlusHeader`: root offset, order `ORDER_P = 4`, key/record sizes, next free offset) and fixed-layout pages (`BPlusPage`) directly on disk using random-access binary file I/O (`fseek`/`fread`/`fwrite`).
- **Full Split & Underflow Rebalancing:** Supports leaf and internal page splits (`splitPage`) on insertion, and bottom-up underflow handling (`rebalanceUnderflow`) via sibling redistribution (`redistributePages`) and page concatenation/merging (`concatenatePages`) on deletion.
- **Fast Range Queries via Linked Leaves:** Leaf pages maintain a `nextLeaf` disk offset pointer, enabling sequential interval scans (`searchRange`) without re-traversing upper index levels.
- **Composite Keys & Disambiguation:** Indexes employees by `(name, birthDate)`, allowing homonyms to be disambiguated by birth date.
- **Interactive Tree Visualization:** Renders the live multi-level B+ Tree hierarchy in the terminal with Unicode box-drawing characters (`├──`, `│`, `└──`).
- **Strict Memory & Warning Discipline:** Configured with `-Wall -Werror -Wextra -Wshadow` and `-fsanitize=address,undefined,leak` in the `Makefile`, alongside checked memory allocation (`mallocSafe`).

---

## Architecture & Disk Layout

| Component | Description |
| :--- | :--- |
| **`BPlusHeader`** | Persistent file header storing `rootPos`, `orderP` (`4`), `keySize`, `recordSize`, and `nextFreeNode`. |
| **`BPlusPage`** | Disk page holding `keyCount`, key array (`keys`), child/record offsets (`pointers`), `isLeaf` flag, and `nextLeaf` link. |
| **`Key`** | Composite search key consisting of employee `name` and `birthDate`. |
| **`Employee`** | Full employee record (`name`, `birthDate`, `parentage`, `contactInfo`, `contractInfo`, and 12-month `paymentHistory`). |

---

## Complexity Analysis

Let $N$ be the number of stored employee records, $B$ the B+ Tree order (`ORDER_P = 4`), and $K$ the number of records returned by a range query:

| Operation | Disk I/O / Time Complexity | Notes |
| :--- | :--- | :--- |
| **Point Search** | $O(\log_B N)$ | Top-down traversal from `rootPos` to a leaf page. |
| **Insertion** | $O(\log_B N)$ | Leaf insertion with recursive page splits (`splitPage`) up to the root. |
| **Deletion** | $O(\log_B N)$ | Leaf removal with bottom-up redistribution or concatenation (`rebalanceUnderflow`). |
| **Range Query** | $O(\log_B N + K)$ | Single traversal to the lower bound followed by sequential `nextLeaf` leaf scans. |

---

## Project Structure

- `main.c`: Interactive CLI menu, database bootstrap (`employees.hrm`), and operation dispatch.
- `Bplus.h` / `Bplus.c`: Generic disk-based B+ Tree engine (`createTree`, `openTree`, `searchKey`, `searchRange`, `insertKey`, `splitPage`, `removeKey`, `rebalanceUnderflow`, `redistributePages`, `concatenatePages`, `printBPlus`).
- `HRM.h` / `HRM.c`: HR data models (`Employee`, `Key`, `Date`, `Parentage`, `ContactInfo`, `ContractInfo`), date validation (`validateDate`), and CRUD/search workflows (`registerEmployee`, `searchEmployee`, `deleteEmployee`, `searchEmployeeRange`, `printEmployeeTree`).
- `Util.h` / `Util.c`: Colored terminal messages (`errorMsg`, `successMsg`) and checked memory allocation (`mallocSafe`).
- `Makefile`: Automates compilation (`HRMSystem.exe`), leak-checked execution (`make run`), and cleanup (`make clean`).
- `employees.hrm`: Pre-populated sample B+ Tree database file.
- `input.txt`: Batch input script for automated employee insertion testing.
- `demo.gif`: Terminal recording demonstrating employee search and B+ Tree index visualization.

---

## How to Compile and Run

### Requirements
- `gcc` compiler (with C11 support)
- `make`
- `libasan` / AddressSanitizer *(if using the default sanitizer flags in `Makefile`)*

### Commands

Compile the project (generates `HRMSystem.exe`):
```bash
make
```

> **Note:** If `libasan` is not installed on your system, override `CFLAGS` and `LDFLAGS` when building:
> ```bash
> make CFLAGS="-O0 -std=c11 -Wall -Wextra" LDFLAGS=""
> ```

Compile and run:
```bash
make run
```

Or run directly after compiling:
```bash
./HRMSystem.exe
```

To populate/test using the batch input file:
```bash
./HRMSystem.exe < input.txt
```

Clean object files (`.o`) and the executable:
```bash
make clean
```

---

## How to Use

When starting `./HRMSystem.exe`, it opens `employees.hrm` (or creates a new B+ Tree file if none exists) and displays the interactive menu:

```text
	===== MENU =====
1. Insert Employee
2. Search Employee
3. Delete Employee
4. Range Listing
5. Display Index Structure
6. Exit
>>
```

1. **Insert Employee (`1`):** Prompts for personal, parental, contact, and contractual fields, then inserts the record into the B+ Tree (or updates an existing employee, including 12-month payment history).
2. **Search Employee (`2`):** Searches by full name and displays the full employee record (prompting for birth date `dd/mm/yyyy` if multiple homonyms exist).
3. **Delete Employee (`3`):** Removes an employee by name (and birth date when needed) and rebalances the B+ Tree on underflow.
4. **Range Listing (`4`):** Prompts for start and end names and prints all employees within the inclusive alphabetical interval via leaf-page scanning.
5. **Display Index Structure (`5`):** Prints the complete B+ Tree hierarchy showing internal keys, leaf markers (`*`), and tree levels.
6. **Exit (`6`):** Closes the database file, frees memory, and exits the program.
