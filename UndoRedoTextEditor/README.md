# Undo–Redo Text Editor Using Stack (C Language)

An academic Data Structures and Algorithms (DSA) project implementing a robust, modular, menu-driven text editor in ISO C11 featuring complete Undo and Redo capabilities backed by singly linked-list stacks.

---

## Table of Contents

1. [Project Title](#1-project-title)
2. [Project Overview](#2-project-overview)
3. [Problem Statement](#3-problem-statement)
4. [Project Objectives](#4-project-objectives)
5. [Why Stack is Used](#5-why-stack-is-used)
6. [Explanation of LIFO Principle](#6-explanation-of-lifo-principle)
7. [System Architecture](#7-system-architecture)
8. [Explanation of Both Stacks (Undo & Redo)](#8-explanation-of-both-stacks-undo--redo)
9. [Data Structures Used](#9-data-structures-used)
10. [Algorithm Descriptions](#10-algorithm-descriptions)
11. [Pseudocode for Important Operations](#11-pseudocode-for-important-operations)
12. [Time and Space Complexity Analysis](#12-time-and-space-complexity-analysis)
13. [File Structure](#13-file-structure)
14. [Compilation Instructions](#14-compilation-instructions)
15. [Execution Instructions](#15-execution-instructions)
16. [Available Commands](#16-available-commands)
17. [Sample Terminal Session](#17-sample-terminal-session)
18. [Limitations and Future Improvements](#18-limitations-and-future-improvements)

---

## 1. Project Title
**Undo–Redo Text Editor Using Stack in C (C11 Standard)**

---

## 2. Project Overview
This project demonstrates the practical application of fundamental data structures—specifically the **Stack** and **Singly Linked Lists**—in building a desktop terminal text editor. 

The software allows users to insert text at any arbitrary index, delete character sequences, view the document buffer, inspect the state of execution histories, undo recent edits, redo undone operations, clear the document safely, and persist document contents to/from the local file system.

Written strictly in standard **C11**, the implementation avoids external libraries or compiler-specific extensions, adhering to rigorous memory safety standards with explicit ownership semantics for dynamically allocated buffers.

---

## 3. Problem Statement
Modern text editors, word processors, and IDEs require users to modify text non-destructively. When mistakes occur or alternative drafting directions are explored, the system must provide mechanisms to roll back recent modifications (Undo) and re-apply reverted modifications (Redo).

The central engineering challenge is to maintain complete synchronization between the visible document buffer and chronological editing actions without excessive memory consumption or corrupting document state upon unexpected errors (such as out-of-memory events).

---

## 4. Project Objectives
- **Demonstrate Data Structure Foundations**: Illustrate the real-world utility of the **LIFO (Last In, First Out)** stack discipline in state management.
- **Dynamic Memory Management**: Implement dynamic allocation (`malloc`, `free`, `memcpy`, `memmove`) safely with zero memory leaks and distinct memory ownership rules.
- **Transactional Consistency**: Ensure document state modifications and history updates either succeed completely or roll back safely.
- **Modular Software Design**: Decouple the stack ADT, document manipulation engine, file I/O system, and CLI command parser into clean, independently maintainable modules.
- **Academic Rigor**: Provide lucid, self-explanatory code suitable for undergraduate viva voce examinations and academic demonstrations.

---

## 5. Why Stack is Used
A stack is an ordered linear collection where insertions and deletions take place at a single terminus known as the **top**.

Text editing history exhibits an inherently **retroactive temporal structure**:
1. The most recent action taken is the first action that must be reverted during an undo request.
2. Reverting an operation requires accessing the exact inverse parameterization (operation type, original position, affected text slice) of that most recent action.
3. Once an action is undone, it becomes the most immediate candidate to be reapplied if the user requests a redo.

A stack naturally models this chronological timeline: pushing an action takes constant time $O(1)$, and popping the most recent action also takes constant time $O(1)$. Alternative structures (such as arrays without fixed heads or singly linked lists without top pointers) would require either linear shifting or complex pointer manipulation to achieve the same semantics.

---

## 6. Explanation of LIFO Principle
**LIFO** stands for **Last-In, First-Out**:
- The element added most recently (`push`) is positioned at the top of the stack.
- The element retrieved and removed first (`pop`) is that same topmost element.

```
       PUSH (Action 3)           POP -> Action 3
             │                          ▲
             ▼                          │
      ┌──────────────┐          ┌──────────────┐
  Top │   Action 3   │      Top │   Action 2   │
      ├──────────────┤          ├──────────────┤
      │   Action 2   │          │   Action 1   │
      ├──────────────┤          ├──────────────┤
  Btm │   Action 1   │      Btm │  (Base Node) │
      └──────────────┘          └──────────────┘
```

In the context of the text editor:
- If a user types `"Hello"` at step 1, and `" World"` at step 2, `" World"` was added **last**.
- When the user presses Undo, `" World"` is the **first** operation removed and reverted.

---

## 7. System Architecture

The editor is decomposed into four modular layers:

```
+--------------------------------------------------------------+
|                     CLI / main.c                             |
|  - Command Tokenization   - Input Sanitization & Bounds      |
+------------------------------+-------------------------------+
                               |
                               v
+--------------------------------------------------------------+
|                    Editor / editor.c                         |
|  - Buffer Manipulation     - Transaction Safety Orchestration|
|  - applyInsert / applyDelete (Raw primitives without history)|
+---------------+------------------------------+---------------+
                |                              |
                v                              v
+-------------------------------+  +---------------------------+
|        Stack / stack.c        |  |     File I/O / fileio.c   |
|  - Singly-Linked Stack Nodes  |  |  - Document Persistence   |
|  - Dynamic Ownership Transfer |  |  - Safe Capacity Loading  |
+-------------------------------+  +---------------------------+
```

### Module Responsibilities:
1. **`stack.h` / `stack.c`**: Pure Stack Abstract Data Type (ADT) implemented via singly linked nodes. Holds metadata (`type`, `position`) and dynamically allocated text copies.
2. **`editor.h` / `editor.c`**: Maintains the text document buffer (4096-byte fixed capacity), orchestrates raw insertions/deletions, and manages the Undo/Redo transaction lifecycle.
3. **`fileio.h` / `fileio.c`**: Handles persistent disk storage, loading text files with strict capacity validation and clearing histories on reload.
4. **`main.c`**: Command loop, robust argument tokenization, and formatted display outputs.

---

## 8. Explanation of Both Stacks (Undo & Redo)

The editor maintains two distinct stacks:
1. **Undo Stack**: Stores previous forward actions. The top element is the next operation to be inverted.
2. **Redo Stack**: Stores undone operations. The top element is the next operation to be reapplied.

### State Transitions:
- **New Edit (Insert/Delete/Clear)**:
  - Operation pushed to **Undo Stack**.
  - **Redo Stack is completely cleared** (branching history rule: once a new timeline begins, future redo states are invalidated).
- **Undo**:
  - Top operation popped from **Undo Stack**.
  - Inverse operation applied to document buffer.
  - Popped operation pushed onto **Redo Stack**.
- **Redo**:
  - Top operation popped from **Redo Stack**.
  - Original operation reapplied to document buffer.
  - Operation pushed back onto **Undo Stack**.

---

## 9. Data Structures Used

### A. Operation Type Enumeration (`OperationType`)
```c
typedef enum {
    OP_INSERT,
    OP_DELETE
} OperationType;
```

### B. Stack Node Structure (`StackNode`)
```c
typedef struct StackNode {
    OperationType type;        /* OP_INSERT or OP_DELETE */
    char *text;                /* Dynamically allocated text string */
    size_t position;           /* Offset index in document */
    struct StackNode *next;    /* Link to underlying node */
} StackNode;
```

### C. Stack Control Structure (`Stack`)
```c
typedef struct {
    StackNode *top;            /* Pointer to head node */
    size_t size;               /* Operation count */
} Stack;
```

### D. Text Editor Structure (`TextEditor`)
```c
#define DOCUMENT_CAPACITY 4096

typedef struct {
    char document[DOCUMENT_CAPACITY]; /* Contiguous text storage */
    size_t length;                    /* Current character count */
    Stack undoStack;                  /* History of forward actions */
    Stack redoStack;                  /* History of undone actions */
} TextEditor;
```

### Memory Ownership Invariant
- When `push()` is invoked, it allocates a new `StackNode` and creates a heap-allocated copy of the input string using `malloc()`.
- When `pop()` is invoked, it removes and frees the `StackNode` container, but **transfers ownership** of `node->text` directly to the caller. The caller must explicitly `free()` this string or re-assign its lifecycle.
- When `clearStack()` or `freeEditor()` is invoked, every remaining node and its associated text buffer is systematically freed.

---

## 10. Algorithm Descriptions

### A. Text Insertion (`insertText`)
1. Validate that insertion index $pos \le length$.
2. Verify $length + strlen(text) < DOCUMENT\_CAPACITY$.
3. Allocate and push an `OP_INSERT` record containing $text$ and $pos$ to the Undo Stack.
4. Shift characters in `document` from index $pos$ through $length$ to the right by $strlen(text)$ using `memmove`.
5. Copy $text$ into `document` starting at $pos$.
6. Update $length \leftarrow length + strlen(text)$ and append null terminator `\0`.
7. Purge the Redo Stack (`clearStack`).

### B. Text Deletion (`deleteText`)
1. Validate that $pos < length$ and $pos + count \le length$.
2. Dynamically allocate a buffer of size $count + 1$ and copy the substring to be deleted.
3. Push an `OP_DELETE` record containing the extracted text and $pos$ to the Undo Stack.
4. Shift characters in `document` from index $pos + count$ to $length$ to the left by $count$ positions using `memmove`.
5. Update $length \leftarrow length - count$ and append null terminator `\0`.
6. Purge the Redo Stack (`clearStack`).

### C. Undo Operation (`undo`)
1. Check if Undo Stack is empty. If empty, print `"Nothing to undo."` and exit.
2. Pop topmost record $(type, text, pos)$ from Undo Stack.
3. Apply inverse modification:
   - If $type == OP\_INSERT$: delete $strlen(text)$ characters starting at $pos$ via `applyDelete`.
   - If $type == OP\_DELETE$: insert $text$ at $pos$ via `applyInsert`.
4. Push the original operation record onto Redo Stack.
5. Free caller-owned text pointer.
6. Display updated document.

### D. Redo Operation (`redo`)
1. Check if Redo Stack is empty. If empty, print `"Nothing to redo."` and exit.
2. Pop topmost record $(type, text, pos)$ from Redo Stack.
3. Reapply original modification:
   - If $type == OP\_INSERT$: insert $text$ at $pos$ via `applyInsert`.
   - If $type == OP\_DELETE$: delete $strlen(text)$ characters starting at $pos$ via `applyDelete`.
4. Push the operation back onto Undo Stack.
5. Free caller-owned text pointer.
6. Display updated document.

### E. Clear Document (`clearDocument`)
1. If $length == 0$, display message that document is already empty.
2. Otherwise, treat clearing as deleting $length$ characters from position $0$. This preserves the entire document in the Undo Stack, allowing complete undo and redo.

---

## 11. Pseudocode for Important Operations

### Stack Push
```
Algorithm PUSH(stack, type, text, position):
    node <- Allocate(sizeof(StackNode))
    if node is NULL then return FALSE
    
    node.text <- Allocate(Length(text) + 1)
    if node.text is NULL then
        Free(node)
        return FALSE
    end if
    
    CopyString(node.text, text)
    node.type <- type
    node.position <- position
    node.next <- stack.top
    stack.top <- node
    stack.size <- stack.size + 1
    return TRUE
```

### Stack Pop
```
Algorithm POP(stack, out_type, out_text, out_position):
    if stack.top is NULL then return FALSE
    
    node <- stack.top
    stack.top <- node.next
    stack.size <- stack.size - 1
    
    *out_type <- node.type
    *out_text <- node.text     // Ownership transferred
    *out_position <- node.position
    
    Free(node)
    return TRUE
```

### Undo Logic
```
Algorithm UNDO(editor):
    if IsEmpty(editor.undoStack) then
        Print("Nothing to undo.")
        return FALSE
    end if
    
    Pop(editor.undoStack, type, text, pos)
    
    if type == OP_INSERT then
        applyDelete(editor, pos, Length(text))
    else if type == OP_DELETE then
        applyInsert(editor, pos, text)
    end if
    
    Push(editor.redoStack, type, text, pos)
    Free(text)
    
    DisplayDocument(editor)
    return TRUE
```

---

## 12. Time and Space Complexity Analysis

| Operation | Time Complexity | Space Complexity | Explanation |
|---|---|---|---|
| `push()` | $O(1)$ | $O(m)$ | Allocates a constant-size node and a copy of string of length $m$. Constant pointer assignments. |
| `pop()` | $O(1)$ | $O(1)$ | Removes head node of linked list and adjusts top pointer. |
| `isEmpty()` | $O(1)$ | $O(1)$ | Direct null check on `stack->top`. |
| `applyInsert()` | $O(n)$ | $O(1)$ | `memmove` shifts up to $n$ characters in contiguous memory. |
| `applyDelete()` | $O(n)$ | $O(1)$ | `memmove` shifts up to $n$ characters in contiguous memory. |
| `insertText()` | $O(n + m)$ | $O(m)$ | String copy into stack node ($m$) plus array shift in document ($n$). |
| `deleteText()` | $O(n + m)$ | $O(m)$ | Substring copy ($m$) plus array shift in document ($n$). |
| `undo()` | $O(n + m)$ | $O(m)$ | Stack pop $O(1)$, array shift $O(n)$, push to redo stack $O(m)$. |
| `redo()` | $O(n + m)$ | $O(m)$ | Stack pop $O(1)$, array shift $O(n)$, push to undo stack $O(m)$. |
| History Storage | — | $O(k + t)$ | For $k$ recorded actions containing a cumulative total of $t$ characters. |

*Note on Array Shifting*: Because the document is represented as a contiguous buffer of length $n$, inserting or deleting at offset $pos$ requires shifting the trailing $n - pos$ characters, yielding linear time $O(n)$.

---

## 13. File Structure

```
UndoRedoTextEditor/
│
├── main.c           # Command-line interface and main loop
├── stack.h          # Stack ADT interface and data definitions
├── stack.c          # Linked-list stack implementation
├── editor.h         # Text editor controller interface
├── editor.c         # Text editor implementation & transaction engine
├── fileio.h         # Document persistence interface
├── fileio.c         # File loading and saving implementation
├── README.md        # Complete academic documentation
├── document.txt     # Created when saving documents
└── test_suite.c     # Comprehensive automated test runner
```

---

## 14. Compilation Instructions

Compile the complete project using the strict flags required:

```bash
gcc -Wall -Wextra -Wpedantic -std=c11 -o editor main.c editor.c stack.c fileio.c
```

### Compiler Flag Explanations:
- `-Wall`: Enables all standard compiler warning diagnostics.
- `-Wextra`: Enables additional aggressive warning checks (unused parameters, sign comparisons, etc.).
- `-Wpedantic`: Enforces strict compliance with ISO C standard, rejecting non-standard GNU extensions.
- `-std=c11`: Compiles strictly under ISO/IEC 9899:2011 standard.
- `-o editor`: Specifies executable output filename.

To compile the automated test suite:
```bash
gcc -Wall -Wextra -Wpedantic -std=c11 -o test_suite test_suite.c editor.c stack.c fileio.c
```

---

## 15. Execution Instructions

### On Windows (PowerShell or Command Prompt):
```powershell
.\editor.exe
```

### On Linux / macOS (Terminal):
```bash
./editor
```

---

## 16. Available Commands

| Command | Syntax | Description | Example |
|---|---|---|---|
| `insert` | `insert <pos> <text>` | Inserts `<text>` starting at index `<pos>`. Supports internal spaces and quotes. | `insert 0 Hello World` |
| `delete` | `delete <pos> <count>` | Deletes `<count>` characters starting at index `<pos>`. | `delete 0 5` |
| `undo` | `undo` | Reverts the most recent action. | `undo` |
| `redo` | `redo` | Re-applies the most recently undone action. | `redo` |
| `show` | `show` | Displays current document buffer. | `show` |
| `history` | `history` | Displays full contents of Undo and Redo stacks. | `history` |
| `clear` | `clear` | Clears document buffer (undoable). | `clear` |
| `save` | `save <filename>` | Saves current document to `<filename>`. | `save document.txt` |
| `load` | `load <filename>` | Loads document from `<filename>` (clears history). | `load document.txt` |
| `help` | `help` | Displays command reference menu. | `help` |
| `quit` | `quit` / `exit` | Frees all memory and terminates program. | `quit` |

---

## 17. Sample Terminal Session

```text
====================================================
   Undo-Redo Text Editor using Stack (C11)
   Type 'help' for command list, 'quit' to exit.
====================================================
Document: (empty)
editor> insert 0 Hello
Document: Hello
editor> insert 5  World
Document: Hello World
editor> delete 0 6
Document: World
editor> undo
Document: Hello World
editor> undo
Document: Hello
editor> redo
Document: Hello World
editor> insert 0 X
Document: XHello World
editor> redo
Nothing to redo.
editor> undo
Document: Hello World
editor> clear
Document: (empty)
editor> undo
Document: Hello World
editor> redo
Document: (empty)
editor> history

================ EDIT HISTORY ================
--- Undo Stack (Total operations: 3) ---
  [TOP OF STACK - Next operation to be processed]
  1. DELETE at position 0: "Hello World"
  2. INSERT at position 5: " World"
  3. INSERT at position 0: "Hello"
  [BOTTOM OF STACK]

--- Redo Stack (Total operations: 0) ---
  (Empty - no operations)

==============================================

editor> save document.txt
Document successfully saved to 'document.txt' (0 bytes).
editor> quit
Exiting editor...
```

---

## 18. Limitations and Future Improvements

### Current Limitations:
1. **Linear Buffer Shifting**: Because the document uses a contiguous 4096-byte array, each insertion or deletion requires $O(n)$ character shifts using `memmove`.
2. **Fixed Maximum Capacity**: Buffer capacity is capped at 4096 bytes (`DOCUMENT_CAPACITY`). Files exceeding 4095 characters cannot be loaded.
3. **Single Line CLI Input**: Input commands read line-by-line; multiline text blocks must be entered sequentially or loaded from a text file.

### Future Improvements for Advanced DSA:
1. **Gap Buffer or Piece Table**: Transitioning from a flat array to a **Gap Buffer** or **Piece Table** would reduce localized insertion and deletion time from $O(n)$ to $O(1)$ amortized.
2. **Rope Data Structure**: For very large documents (megabytes/gigabytes), implementing a **Rope** (balanced binary tree of string fragments) provides $O(\log n)$ operations.
3. **Composite / Grouped Undo**: Grouping multiple consecutive character keystrokes into a single word-level undo action.
4. **History Size Limits**: Capping the maximum depth of the undo stack to prevent unbounded memory usage during long editing sessions.
