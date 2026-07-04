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

- **Generic Disk-Based B+ Tree Engine (`Bplus.h` / `Bplus.c`):** Decoupled from the HR domain via generic `void *` keys and records (`tamanhoChave`, `tamanhoRegistro`), comparator callbacks (`comparaChaves`), and printer callbacks.
- **Direct Binary Disk Persistence (`funcionarios.rh`):** Stores tree metadata (`CabecalhoBPlus`: root offset, order `ORDEM_P = 4`, key/record sizes, next free offset) and fixed-layout pages (`PaginaBPlus`) directly on disk using random-access binary file I/O (`fseek`/`fread`/`fwrite`).
- **Full Split & Underflow Rebalancing:** Supports leaf and internal page splits (`cisaoPagina`) on insertion, and bottom-up underflow handling (`BalancearArvoreUnderflow`) via sibling redistribution (`redistribuicaoPagina`) and page concatenation/merging (`concatenacao`) on deletion.
- **Fast Range Queries via Linked Leaves:** Leaf pages maintain a `proximaFolha` disk offset pointer, enabling sequential interval scans (`buscarPorIntervalo`) without re-traversing upper index levels.
- **Composite Keys & Disambiguation:** Indexes employees by `(Nome, dataNascimento)`, allowing homonyms to be disambiguated by birth date.
- **Interactive Tree Visualization:** Renders the live multi-level B+ Tree hierarchy in the terminal with Unicode box-drawing characters (`├──`, `│`, `└──`).
- **Strict Memory & Warning Discipline:** Configured with `-Wall -Werror -Wextra -Wshadow` and `-fsanitize=address,undefined,leak` in the `Makefile`, alongside checked memory allocation (`mallocSafe`).

---

## Architecture & Disk Layout

| Component | Description |
| :--- | :--- |
| **`CabecalhoBPlus`** | Persistent file header storing `posRaiz`, `ordemP` (`4`), `tamanhoChave`, `tamanhoRegistro`, and `proxNolivre`. |
| **`PaginaBPlus`** | Disk page holding `qtdChaves`, key array (`chaves`), child/record offsets (`ponteiros`), `ehfolha` flag, and `proximaFolha` link. |
| **`Chave`** | Composite search key consisting of employee name (`Nome`) and birth date (`dataNascimento`). |
| **`Funcionario`** | Full employee record (`Nome`, `dataNascimento`, `filicao`, `dadosContato`, `dadosContratuais`, and 12-month `historicoPagamentos`). |

---

## Complexity Analysis

Let $N$ be the number of stored employee records, $B$ the B+ Tree order (`ORDEM_P = 4`), and $K$ the number of records returned by a range query:

| Operation | Disk I/O / Time Complexity | Notes |
| :--- | :--- | :--- |
| **Point Search** | $O(\log_B N)$ | Top-down traversal from `posRaiz` to a leaf page. |
| **Insertion** | $O(\log_B N)$ | Leaf insertion with recursive page splits (`cisaoPagina`) up to the root. |
| **Deletion** | $O(\log_B N)$ | Leaf removal with bottom-up redistribution or concatenation (`BalancearArvoreUnderflow`). |
| **Range Query** | $O(\log_B N + K)$ | Single traversal to the lower bound followed by sequential `proximaFolha` leaf scans. |

---

## Project Structure

- `main.c`: Interactive CLI menu, database bootstrap (`funcionarios.rh`), and operation dispatch.
- `Bplus.h` / `Bplus.c`: Generic disk-based B+ Tree engine (`criaArvore`, `abrirArvore`, `buscarChave`, `buscarPorIntervalo`, `insereChave`, `cisaoPagina`, `removeChave`, `BalancearArvoreUnderflow`, `redistribuicaoPagina`, `concatenacao`, `imprimeBPlus`).
- `RH.h` / `RH.c`: HR data models (`Funcionario`, `Chave`, `Data`, `Filiacao`, `DadosContato`, `DadosContratuais`), date validation (`confereData`), and CRUD/search workflows (`cadastrarFuncionario`, `buscaFuncionario`, `excluirFuncionario`, `buscaIntervaloFuncionario`, `imprimeArvoreFuncionario`).
- `Util.h` / `Util.c`: Colored terminal messages (`erro`, `exito`) and checked memory allocation (`mallocSafe`).
- `Makefile`: Automates compilation (`SistemaRH.exe`), leak-checked execution (`make run`), and cleanup (`make clean`).
- `funcionarios.rh`: Pre-populated sample B+ Tree database file.
- `input.txt`: Batch input script for automated employee insertion testing.
- `demo.gif`: Terminal recording demonstrating employee search and B+ Tree index visualization.

---

## How to Compile and Run

### Requirements
- `gcc` compiler (with C11 support)
- `make`
- `libasan` / AddressSanitizer *(if using the default sanitizer flags in `Makefile`)*

### Commands

Compile the project (generates `SistemaRH.exe`):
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
./SistemaRH.exe
```

To populate/test using the batch input file:
```bash
./SistemaRH.exe < input.txt
```

Clean object files (`.o`) and the executable:
```bash
make clean
```

---

## How to Use

When starting `./SistemaRH.exe`, it opens `funcionarios.rh` (or creates a new B+ Tree file if none exists) and displays the interactive menu:

```text
	===== MENU =====
1. Inserir Funcionário
2. Buscar Funcionário
3. Excluir Funcionário
4. Listagem por Intervalo
5. Exibir Estrutura do Índice
6. Sair
>>
```

1. **Insert Employee (`1`):** Prompts for personal, parental, contact, contractual, and 12-month payment history fields, then inserts the record into the B+ Tree.
2. **Search Employee (`2`):** Searches by full name and displays the full employee record (prompting for birth date `dd/mm/yyyy` if multiple homonyms exist).
3. **Delete Employee (`3`):** Removes an employee by name (and birth date when needed) and rebalances the B+ Tree on underflow.
4. **Range Listing (`4`):** Prompts for start and end names and prints all employees within the inclusive alphabetical interval via leaf-page scanning.
5. **Display Index Structure (`5`):** Prints the complete B+ Tree hierarchy showing internal keys, leaf markers (`*`), and tree levels.
6. **Exit (`6`):** Closes the database file, frees memory, and exits the program.
