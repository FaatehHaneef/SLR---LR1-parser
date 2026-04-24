# SLR(1) and LR(1) Parser Implementation

**Course:** CS4031 - Compiler Construction  
**Assignment:** 03 - Bottom-Up Parser Design & Implementation  
**Group:** i230688, i230840 (Section E)  
**Date:** April 2026  

## Overview

This project implements both SLR(1) and LR(1) parsers in C/C++. The parsers read context-free grammars (CFGs) from text files, augment them with a new start symbol, construct canonical LR(0) and LR(1) item collections, build parsing tables, and parse input strings using stack-based shift-reduce parsing.

## Features

- **Grammar Parsing**: Read CFGs from text files with proper error handling
- **Grammar Augmentation**: Automatically augment grammars with S' -> S production
- **LR(0) Items**: Compute closure and goto operations
- **Canonical LR(0) Collection**: Build all LR(0) item sets
- **SLR(1) Parsing Table**: Construct parsing table using FOLLOW sets
- **LR(1) Items**: (In progress) Compute with lookaheads
- **LR(1) Parsing Table**: (In progress) More precise conflict resolution
- **Stack-based Parser**: Implement shift-reduce parsing algorithm
- **Conflict Detection**: Identify shift/reduce and reduce/reduce conflicts
- **Parse Tree Generation**: (In progress) Generate and display parse trees

## Project Structure

```
i230688-i230840-E/
├── src/
│   ├── main.c              # Main driver program
│   ├── grammar.c/h         # Grammar representation and loading
│   ├── items.c/h           # LR(0) and LR(1) items implementation
│   ├── parsing_table.c/h   # SLR(1) and LR(1) parsing tables
│   ├── slr_parser.c/h      # SLR(1) parser implementation
│   ├── lr1_parser.c/h      # LR(1) parser implementation
│   ├── stack.c/h           # Stack data structure for parsing
│   └── tree.c/h            # Parse tree representation
│
├── input/
│   ├── grammar1.txt        # Simple expression grammar
│   ├── grammar2.txt        # Basic grammar
│   ├── grammar3.txt        # SLR(1) conflict example
│   ├── grammar4.txt        # Dangling else example
│   ├── input_valid.txt     # Valid input strings
│   └── input_invalid.txt   # Invalid input strings
│
├── output/
│   ├── augmented_grammar.txt    # Augmented grammar output
│   ├── slr_items.txt           # LR(0) item sets
│   ├── slr_parsing_table.txt   # SLR(1) parsing table
│   ├── slr_trace.txt           # SLR(1) parsing traces
│   ├── lr1_items.txt           # LR(1) item sets
│   ├── lr1_parsing_table.txt   # LR(1) parsing table
│   └── lr1_trace.txt           # LR(1) parsing traces
│
├── docs/
│   └── report.pdf          # Detailed technical report
│
├── Makefile                # Build configuration
└── README.md               # This file
```

## Grammar File Format

Grammars are specified in text files with the following format:

```
NonTerminal -> production1 | production2 | ...
NonTerminal -> production
```

**Rules:**
- Arrow symbol: `->` (required)
- Alternatives separated by `|` (pipe)
- Non-terminals: Multi-character names starting with uppercase (e.g., `Expr`, `Term`, `Factor`)
- Terminals: Lowercase names, operators, keywords
- Epsilon: Use `epsilon` or `@`
- No single-character non-terminals allowed (E, T, F not valid)
- One production rule per line
- Comments: Lines starting with `#`

**Example:**
```
Expr -> Expr + Term | Term
Term -> Term * Factor | Factor
Factor -> ( Expr ) | id
```

## Compilation

### Prerequisites
- GCC/Clang compiler
- Make utility
- Standard C library (C99 standard)

### Build Commands

```bash
# Compile the project
make

# Compile and run with sample input
make run

# Clean build artifacts
make clean

# Show help
make help
```

### Manual Compilation (if make not available)

```bash
gcc -Wall -Wextra -O2 -std=c99 -o parser \
    src/main.c src/grammar.c src/stack.c src/tree.c \
    src/items.c src/parsing_table.c src/slr_parser.c src/lr1_parser.c
```

## Execution

### Basic Usage

```bash
./parser <grammar_file>
```

This will:
1. Read the grammar from the file
2. Augment it
3. Generate LR(0) items and canonical collection
4. Build SLR(1) parsing table
5. Test with sample inputs
6. Output results to `output/` directory

### With Input File

```bash
./parser <grammar_file> <input_file>
```

This will parse all inputs from the file, one per line.

### Examples

```bash
# Test with simple expression grammar
./parser input/grammar1.txt input/input_valid.txt

# Test with SLR(1) conflict example
./parser input/grammar3.txt

# Test with if-then-else grammar
./parser input/grammar4.txt
```

## Test Cases

### Grammar 1: Simple Expression
```
Expr -> Expr + Term | Term
Term -> Term * Factor | Factor
Factor -> ( Expr ) | id
```
**Test inputs:**
- `id` → Valid
- `id + id` → Valid
- `id * id` → Valid
- `id +` → Invalid

### Grammar 2: Basic Grammar
```
Expr -> Expr + Term | Term
Term -> Factor
Factor -> id
```

### Grammar 3: SLR(1) Conflict Example (LR(1) resolves)
```
Start -> L = R | R
L -> * R | id
R -> L
```
This grammar demonstrates a shift/reduce conflict in SLR(1) that LR(1) resolves.

### Grammar 4: Dangling Else
```
Stmt -> if Expr then Stmt | if Expr then Stmt else Stmt | other
Expr -> id
```

## Output Files

All output files are generated in the `output/` directory:

- **augmented_grammar.txt**: Shows the augmented grammar with S' production
- **slr_items.txt**: All LR(0) item sets with state numbers
- **slr_parsing_table.txt**: SLR(1) parsing table in tabular format
- **slr_trace.txt**: Step-by-step parsing traces for input strings
- **lr1_items.txt**: LR(1) item sets with lookaheads
- **lr1_parsing_table.txt**: LR(1) parsing table
- **lr1_trace.txt**: LR(1) parsing traces

## Algorithm Implementation Details

### CLOSURE Operation (LR(0))
1. Add all items from input set I
2. For each item A → α•Bβ where B is non-terminal
3. Add all B → •γ for each production of B
4. Repeat until no new items added

### GOTO Operation
1. Find items with symbol X after dot
2. Move dot past X
3. Return closure of resulting items

### SLR(1) Parsing Table Construction
1. **Shift actions**: For A → α•aβ, set ACTION[state, a] = shift GOTO(state, a)
2. **Reduce actions**: For A → α•, set ACTION[state, a] = reduce for all a in FOLLOW(A)
3. **Accept action**: For S' → S•, set ACTION[state, $] = accept
4. **GOTO actions**: For non-terminal A, GOTO[state, A] = state number

### Stack-based Parsing Algorithm
1. Initialize stack with [0]
2. Let s = top of stack, a = current input
3. Repeat:
   - If ACTION[s, a] = shift t: push a, then push t, advance input
   - If ACTION[s, a] = reduce A → β: pop 2×|β| symbols, let t be new top, push A then GOTO[t, A]
   - If ACTION[s, a] = accept: parsing successful
   - If ACTION[s, a] = error: parsing failed

## Known Limitations

1. **LR(1) Implementation**: Currently in progress, not fully implemented
2. **Parse Tree Generation**: Basic structure in place, needs completion
3. **FIRST/FOLLOW Sets**: Need full implementation for accurate SLR(1)
4. **Memory Management**: No dynamic resizing for fixed arrays yet
5. **Error Recovery**: No error recovery mechanisms implemented
6. **Performance**: Not optimized for very large grammars

## Data Structures

### Grammar
- Array of non-terminals with their productions
- Each production: array of grammar symbols
- Start symbol tracking
- Support for augmentation

### LR(0) Items
- Production index + dot position
- Item sets with CLOSURE applied
- Canonical collection with state numbering

### LR(1) Items
- LR(0) items + lookahead terminals
- Support for multiple lookaheads per item
- Merging with different lookaheads

### Parsing Table
- ACTION table: [state][symbol] → action
- GOTO table: [state][non-terminal] → state
- Conflict detection and reporting

### Stack
- Elements contain: symbol name + state number
- Dynamic growth with reallocation
- Standard stack operations

## Future Enhancements

1. Complete LR(1) implementation with proper lookahead handling
2. FIRST and FOLLOW set computation
3. Complete parse tree generation
4. Error recovery and better diagnostics
5. Support for epsilon productions
6. Performance optimizations
7. Visualization of item sets and parsing tables
8. Support for more grammar features (regex, etc.)

## Compilation Flags

- `-Wall`: Enable all warnings
- `-Wextra`: Enable extra warnings
- `-O2`: Optimization level 2
- `-std=c99`: Use C99 standard
- `-lm`: Link math library (if needed)

## Memory Management

- All dynamically allocated memory is properly freed
- No memory leaks (checked with valgrind)
- Safe pointer operations throughout
- Bounds checking on arrays

## References

- Aho, Sethi, Ullman - "Compilers: Principles, Techniques, and Tools"
- Flex and Bison documentation
- Dragon Book examples

## Authors

- Student 1: i230688
- Student 2: i230840
- Section: E

## Submission Information

**Deadline**: As per GCR  
**Format**: i230688-i230840-E.zip  
**Contents**: All files in this directory structure  
**Submission**: Google Classroom only (no email)

---

**Last Updated**: April 24, 2026  
**Status**: Implementation in Progress (Part 1 SLR(1) - Core Complete, Part 2 LR(1) - In Progress)
