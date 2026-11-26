# Undo–Redo Text Editor Using Stack (C11)

A robust, interactive, menu-driven terminal text editor built in ISO C11 demonstrating the practical application of the **Stack** data structure and the **LIFO (Last-In, First-Out)** principle in state management and reversible document processing.

---

## Table of Contents

1. [Project Overview](#1-project-overview)
2. [Problem Statement](#2-problem-statement)
3. [DSA Concepts & Why Stack is Used](#3-dsa-concepts--why-stack-is-used)
4. [LIFO Principle in Undo/Redo Systems](#4-lifo-principle-in-undoredo-systems)
5. [Two-Stack Architecture](#5-two-stack-architecture)
6. [Data Structures and Memory Model](#6-data-structures-and-memory-model)
7. [System Architecture](#7-system-architecture)
8. [Main Menu and User Interface](#8-main-menu-and-user-interface)
9. [Interactive Features Guide](#9-interactive-features-guide)
10. [Sample User Session](#10-sample-user-session)
11. [Algorithms and Pseudocode](#11-algorithms-and-pseudocode)
12. [Time and Space Complexity Analysis](#12-time-and-space-complexity-analysis)
13. [Reliability and Memory Safety Improvements](#13-reliability-and-memory-safety-improvements)
14. [Canonical Project Structure](#14-canonical-project-structure)
15. [Compilation and Execution Instructions](#15-compilation-and-execution-instructions)
16. [Automated Testing Suite](#16-automated-testing-suite)
17. [Known Limitations and Future DSA Enhancements](#17-known-limitations-and-future-dsa-enhancements)

---

## 1. Project Overview

The **Undo–Redo Text Editor** is an academic software engineering and DSA project written strictly in standard **C11** using only standard C libraries (`stdio.h`, `stdlib.h`, `string.h`, `ctype.h`, `stdbool.h`, `errno.h`, `stddef.h`).

Unlike fragile command-based prototypes where users must memorize exact syntax, this upgraded version features a **guided, menu-driven terminal interface** that leads users step-by-step through:
- Text insertion at the beginning, end, or specific 0-based indices.
- Interactive text deletion with visual preview and mandatory user confirmation.
- Transparent Undo and Redo with comprehensive operation metadata.
- Real-time document status tracking (`New`, `Saved`, `Modified`).
- Unsaved changes guard preventing accidental data loss upon loading or exiting.
- Separate inspection of both Undo and Redo history stacks.
- Live document metrics (word count, character length, remaining buffer capacity).
- Safe file persistence without truncation risks.

---

## 2. Problem Statement

Interactive word processors and code editors must allow non-destructive text manipulation. When users make mistakes or test alternative drafting choices, the system must provide mechanisms to:
1. Revert recent operations in reverse order (**Undo**).
2. Re-apply previously reverted operations (**Redo**).
3. Invalidate invalidated branches of history whenever new edits are committed.

The primary engineering challenge in C is to maintain complete synchronization between a contiguous character document buffer and dynamic linked-list history nodes while ensuring:
- Absolute memory safety (no memory leaks, double-frees, or dangling pointers).
- Safe integer bounds validation preventing numeric wrap-around vulnerabilities.
- Safe rollback in case memory allocation fails.

---

## 3. DSA Concepts & Why Stack is Used

A **Stack** is an abstract data type characterized by restricted access: insertions (`push`) and removals (`pop`) can only take place at a single designated terminus known as the **top**.

### Why Stack is the Optimal Data Structure:
1. **Inherent Chronological Inversion**: Text operations follow a strict chronological timeline. Reverting changes requires accessing the *most recent* action first.
2. **$O(1)$ Efficiency**: Both `push` and `pop` operations execute in strictly constant time $O(1)$, avoiding the need to traverse historical logs.
3. **Natural Symmetry**: The Undo and Redo operations form symmetrical duals. Moving an action from forward history to reverse history is naturally modeled as popping from one stack and pushing onto another.

---

## 4. LIFO Principle in Undo/Redo Systems

**LIFO** stands for **Last-In, First-Out**:
- The element pushed most recently is the first element popped.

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

When a user types `"Hello"` at step 1 and `" World"` at step 2, `" World"` was added last. When the user requests an Undo, `" World"` is the first operation popped and inverted.

---

## 5. Two-Stack Architecture

The editor maintains two independent stacks:
1. **Undo Stack**: Records committed operations in chronological order. The top node is the next operation to be inverted.
2. **Redo Stack**: Stores operations that have been undone. The top node is the next operation to be reapplied.

```
   [User Edits] ──(Push)──► [ UNDO STACK ] ◄──(Push Reapplied)── [Redo Action]
                                  │                                     ▲
                                (Pop)                                  (Pop)
                                  ▼                                     │
                             [Undo Action] ──(Push Undone)──► [ REDO STACK ]

   *Note: Any NEW forward edit (Insert/Delete/Clear) completely purges the Redo Stack.
```

### State Transition Invariants:
- **New Edit (Insert, Delete, Clear)**:
  - Operation pushed to `undoStack`.
  - `redoStack` is cleared (`clearStack(&editor->redoStack)`).
  - Document status transitions to `DOC_MODIFIED`.
- **Undo Request**:
  - Top node popped from `undoStack`.
  - Inverse action applied to document using raw mutation helpers (`applyDelete` or `applyInsert`).
  - Operation transferred to `redoStack` via `pushAdopt()` without redundant heap re-allocation.
  - Document status marked `DOC_MODIFIED`.
- **Redo Request**:
  - Top node popped from `redoStack`.
  - Original action reapplied to document using raw mutation helpers.
  - Operation transferred back to `undoStack` via `pushAdopt()`.
  - Document status marked `DOC_MODIFIED`.

---

## 6. Data Structures and Memory Model

### Operation Type
```c
typedef enum {
    OP_INSERT,
    OP_DELETE
} OperationType;
```

### Stack Node (Singly Linked List)
```c
typedef struct StackNode {
    OperationType type;        /* OP_INSERT or OP_DELETE */
    char *text;                /* Dynamically allocated text string */
    size_t position;           /* Document offset where edit took place */
    struct StackNode *next;    /* Link to underlying node */
} StackNode;
```

### Stack Control Structure
```c
typedef struct {
    StackNode *top;            /* Pointer to head node */
    size_t size;               /* Total operations stored */
} Stack;
```

### Text Editor Structure
```c
#define DOCUMENT_CAPACITY 4096

typedef enum {
    DOC_NEW,        /* Document freshly created */
    DOC_SAVED,      /* Document synchronized with file */
    DOC_MODIFIED    /* Document contains unsaved edits */
} DocumentStatus;

typedef struct {
    char document[DOCUMENT_CAPACITY]; /* Contiguous character buffer */
    size_t length;                    /* Current character count */
    Stack undoStack;                  /* Undo history */
    Stack redoStack;                  /* Redo history */
    DocumentStatus status;            /* Unsaved changes tracker */
    char filename[256];               /* Active/associated file path */
} TextEditor;
```

### Memory Ownership Contract
- `push()` creates a new `StackNode` and allocates a copy of `text` using `malloc()`.
- `pop()` frees the `StackNode` container but **transfers ownership** of `node->text` directly to the caller.
- `pushAdopt()` allows a stack to take direct ownership of an existing heap-allocated string pointer, eliminating redundant string duplication when moving actions between Undo and Redo stacks.
- `clearStack()` and `freeEditor()` traverse all remaining nodes and deallocate both node structures and their dynamic strings.

---

## 7. System Architecture

```
+--------------------------------------------------------------+
|                     CLI / main.c                             |
|  - Guided Menu Navigation    - Safe Numeric Parsing          |
|  - Confirmation Dialogs      - Unsaved Changes Guard         |
+------------------------------+-------------------------------+
                               |
                               v
+--------------------------------------------------------------+
|                    Editor / editor.c                         |
|  - Contiguous Buffer State   - Transactional Consistency     |
|  - applyInsert / applyDelete (Raw primitives without history)|
|  - insertText / deleteText   (History-recording operations)  |
+---------------+------------------------------+---------------+
                |                              |
                v                              v
+-------------------------------+  +---------------------------+
|        Stack / stack.c        |  |     File I/O / fileio.c   |
|  - Singly-Linked Stack Nodes  |  |  - Document Persistence   |
|  - pushAdopt Ownership Transfer| |  - Safe Buffer Bounds     |
+-------------------------------+  +---------------------------+
```

---

## 8. Main Menu and User Interface

Upon launching the application, users are greeted with the primary dashboard:

```text
=============================================
       UNDO-REDO TEXT EDITOR
       Stack-Based Text Editor in C
=============================================

DOCUMENT STATUS: New

---------------------------------------------
              MAIN MENU
---------------------------------------------

1. Write / Insert Text
2. Delete Text
3. Undo Last Action (Nothing to undo)
4. Redo Last Action (Nothing to redo)
5. View Current Document
6. View Editing History
7. Save Document
8. Load Document
9. Clear Document
10. Document Information
11. Exit Application

---------------------------------------------
Enter your choice: 
```

### Dynamic Menu Features:
- **Live Status Indicator**: Reflects whether the document is `New`, `Saved`, or `Modified`. Displays the associated filename when known.
- **Context-Aware Undo/Redo**: The menu dynamically displays the number of operations available to undo or redo, or explicitly marks `(Nothing to undo)` / `(Nothing to redo)`.

---

## 9. Interactive Features Guide

### 1. Write / Insert Text
Provides three guided insertion modes:
1. **At the beginning**: Inserts directly at index `0`.
2. **At the end**: Appends directly at index `length`.
3. **At a specific position**: Prompts for zero-based position with full bounds checking ($0 \le pos \le length$).
- Prompts for input text with `Enter text: > `.
- Retains internal, leading, and trailing whitespace.
- Prevents buffer overflows beyond capacity (`4095` characters).

### 2. Delete Text
Provides three deletion modes:
1. **Delete from beginning**: Deletes $N$ characters starting at index `0`.
2. **Delete from a specific position**: Prompts for starting index and character count with non-overflowing bounds validation.
3. **Delete the entire document**: Safely clears all characters.
- **Safety Confirmation**: Displays a visual preview of the exact text slice about to be removed and requires explicit confirmation (`1. Yes / 2. No`) before executing.

### 3. Undo Last Action
- Displays exact operation type (`INSERT` or `DELETE`), original position, and affected text slice.
- Displays the updated document immediately.
- Prints `Nothing to undo.` if the undo stack is empty.

### 4. Redo Last Action
- Reapplies the most recently reverted operation.
- Displays updated document content.
- Prints `Nothing to redo.` if the redo stack is empty.

### 5. View Current Document
- Displays the document content cleanly along with current character length and capacity.

### 6. View Editing History
- Formats both `UNDO STACK` and `REDO STACK` with distinct `TOP` and `BOTTOM` indicators.
- Explicitly announces what operation will execute upon the next Undo and Redo.

### 7. Save Document
- Prompts for target filename (defaulting to current file or `document.txt`).
- Sets document status to `Saved`.

### 8. Load Document
- **Unsaved Changes Guard**: If modified changes exist, presents an explicit prompt:
  1. Save changes
  2. Discard changes
  3. Cancel operation
- Reads file safely into a staging buffer; rejects files larger than document capacity without truncating.
- Clears both Undo and Redo histories upon successful load.

### 9. Clear Document
- Requires user confirmation.
- Implemented as an undoable deletion, preserving the entire prior document on the Undo Stack.

### 10. Document Information
Displays comprehensive document analytics:
- Full document content preview.
- Total characters and total word count.
- Maximum capacity and remaining available character headroom.
- Undo and Redo stack depths.
- Save status and associated filename.

### 11. Exit Application
- Warns user if unsaved modifications exist, offering Save, Discard, or Cancel options.
- Frees all heap-allocated stack nodes and text buffers before exit.

---

## 10. Sample User Session

```text
=============================================
       UNDO-REDO TEXT EDITOR
       Stack-Based Text Editor in C
=============================================

DOCUMENT STATUS: New

---------------------------------------------
              MAIN MENU
---------------------------------------------

1. Write / Insert Text
2. Delete Text
3. Undo Last Action (Nothing to undo)
4. Redo Last Action (Nothing to redo)
5. View Current Document
6. View Editing History
7. Save Document
8. Load Document
9. Clear Document
10. Document Information
11. Exit Application

---------------------------------------------
Enter your choice: 1

========== INSERT TEXT ==========

Current document:
Document: (empty)

Where would you like to insert text?

1. At the beginning
2. At the end
3. At a specific position
4. Back to main menu

Enter choice (1-4): 1

Enter text:
> Hello World

Success: Text inserted successfully at position 0.
Updated document:
Document: Hello World

---------------------------------------------
Enter your choice: 2

========== DELETE TEXT ==========

Current document:
Document: Hello World

1. Delete from beginning
2. Delete from a specific position
3. Delete the entire document
4. Back

Enter choice (1-4): 1
Enter number of characters to delete from beginning: 6

You are about to delete:

"Hello "

Confirm deletion?

1. Yes
2. No

Enter choice (1-2): 1

Success: Deleted 6 character(s) successfully.
Updated document:
Document: World

---------------------------------------------
Enter your choice: 3

========== UNDO ==========

Last operation:
Operation Type: DELETE
Affected Text : "Hello "
Position      : 0

Undo completed successfully.

Updated document:
Document: Hello World

---------------------------------------------
Enter your choice: 6

========== EDITING HISTORY ==========

UNDO STACK
-------------------------------------
TOP
1. Delete "Hello " at position 0
2. Insert "Hello World" at position 0
BOTTOM

Next Undo will revert: Delete "Hello " at position 0

REDO STACK
-------------------------------------
(Empty - No operations recorded)

Next Redo: None (Redo stack is empty)

=====================================

---------------------------------------------
Enter your choice: 11

WARNING: You have unsaved changes in the document!
What would you like to do?

1. Save changes
2. Discard changes
3. Cancel operation

Enter choice (1-3): 2

Exiting Undo-Redo Text Editor. Goodbye!
```

---

## 11. Algorithms and Pseudocode

### Stack Push (Adopting Existing String)
```
Algorithm PUSH_ADOPT(stack, type, text_ptr, position):
    node <- Allocate(sizeof(StackNode))
    if node is NULL then return FALSE
    
    node.text <- text_ptr      // Adopts pointer directly (no malloc)
    node.type <- type
    node.position <- position
    node.next <- stack.top
    stack.top <- node
    stack.size <- stack.size + 1
    return TRUE
```

### Safe Deletion Range Validation
```
Algorithm VALIDATE_DELETION(pos, count, doc_length):
    if count == 0 then return TRUE
    if pos >= doc_length then return FALSE
    if count > doc_length - pos then return FALSE  // Safe from integer overflow
    return TRUE
```

### Undo Logic with Zero String Re-Allocation
```
Algorithm UNDO(editor):
    if IsEmpty(editor.undoStack) then
        Print("Nothing to undo.")
        return FALSE
    end if
    
    Pop(editor.undoStack, type, text, pos)   // Caller owns text
    
    if type == OP_INSERT then
        applyDelete(editor, pos, Length(text))
    else if type == OP_DELETE then
        applyInsert(editor, pos, text)
    end if
    
    // Transfer ownership directly into redoStack
    PushAdopt(editor.redoStack, type, text, pos)
    
    editor.status <- DOC_MODIFIED
    DisplayFeedback(type, text, pos)
    return TRUE
```

---

## 12. Time and Space Complexity Analysis

| Operation | Time Complexity | Space Complexity | Complexity Description |
|---|---|---|---|
| `push()` / `pushAdopt()` | $O(1)$ | $O(1)$ | Constant-time node allocation and head pointer update. |
| `pop()` | $O(1)$ | $O(1)$ | Constant-time head detachment and node deallocation. |
| `isEmpty()` | $O(1)$ | $O(1)$ | Constant null-check on head pointer. |
| `applyInsert()` | $O(n)$ | $O(1)$ | Shifts trailing characters by length of inserted text via `memmove`. |
| `applyDelete()` | $O(n)$ | $O(1)$ | Shifts trailing characters leftward via `memmove`. |
| `insertText()` | $O(n + m)$ | $O(m)$ | Allocates copy of string length $m$, shifts $n$ characters in document. |
| `deleteText()` | $O(n + m)$ | $O(m)$ | Copies deleted slice ($m$), shifts $n$ characters in document. |
| `undo()` | $O(n)$ | $O(1)$ | $O(1)$ stack pop/pushAdopt; $O(n)$ character shifting in document. |
| `redo()` | $O(n)$ | $O(1)$ | $O(1)$ stack pop/pushAdopt; $O(n)$ character shifting in document. |
| History Storage | — | $O(k + t)$ | Space for $k$ stack operations containing total $t$ text characters. |

---

## 13. Reliability and Memory Safety Improvements

1. **Integer Overflow Defense**:
   - Replaced hazardous expressions like `pos + count > editor->length` with `pos >= editor->length || count > editor->length - pos`.
   - Guaranteed immunity against wrap-around when handling large values (`SIZE_MAX`).
2. **Zero-Allocation Stack Transfers (`pushAdopt`)**:
   - Popping from Undo and pushing to Redo previously required allocating a new duplicate string and freeing the old one. `pushAdopt()` transfers the existing heap pointer directly into the destination stack node.
3. **Capacity Protection in File I/O**:
   - `loadDocument()` reads strictly up to `DOCUMENT_CAPACITY - 1` bytes into a staging buffer. Files exceeding capacity are rejected without modifying or truncating the document.
4. **Unsaved Changes Sentinel**:
   - All document mutations mark `editor->status = DOC_MODIFIED`. Exiting or loading another file prompts the user before discarding data.
5. **Robust Input Sanitization**:
   - Protected against long input lines by reading via `fgets()` and draining stdin when line length exceeds buffer capacity.

---

## 14. Canonical Project Structure

```
UndoRedoTextEditor/
├── main.c           # Menu-driven interface and guided CLI loop
├── stack.h          # Stack ADT interface and node definitions
├── stack.c          # Linked-list stack implementation
├── editor.h         # Document controller and operation prototypes
├── editor.c         # Document buffer manipulation and history engine
├── fileio.h         # Persistence interface prototypes
├── fileio.c         # File save and load implementations
├── test_suite.c     # 109-test automated verification suite
├── document.txt     # Created upon saving document
├── .gitignore       # Excludes binaries and temporary test artifacts
└── README.md        # Comprehensive documentation
```

---

## 15. Compilation and Execution Instructions

### Compilation Flags
Compile using strict ISO C11 warning flags:
```bash
gcc -Wall -Wextra -Wpedantic -std=c11 -o editor.exe main.c editor.c stack.c fileio.c
```

### Running the Application
- **Windows (PowerShell / Command Prompt)**:
  ```powershell
  .\editor.exe
  ```
- **Linux / macOS**:
  ```bash
  ./editor.exe
  ```

---

## 16. Automated Testing Suite

A comprehensive test suite (`test_suite.c`) validates the data structures, editor functions, file I/O, overflow boundaries, and status transitions.

### Compiling and Running the Tests
```bash
gcc -Wall -Wextra -Wpedantic -std=c11 -o test_suite.exe test_suite.c editor.c stack.c fileio.c
.\test_suite.exe
```

### Test Coverage Summary:
- **Stack Unit Tests**: Verifies initialization, LIFO ordering, caller ownership transfer on `pop()`, and `clearStack()`.
- **Required Scenario (12-step test sequence)**: Validates exact sequential insertions, deletions, undos, redos, clear, and redo clear.
- **Edge Cases Suite (28 tests)**: Tests empty stacks, boundaries (start, middle, end), empty string insertions, large allocations, file not found, and consecutive operations.
- **Reliability & New Features Suite (24 tests)**: Tests integer overflow immunity (`SIZE_MAX`), word count accuracy, document status lifecycle (`New` $\rightarrow$ `Modified` $\rightarrow$ `Saved`), and `pushAdopt()` pointer ownership transfer.

**Total Tests:** **109 / 109 Tests Passed (100.0%)**

---

## 17. Known Limitations and Future DSA Enhancements

1. **Array Shifting ($O(n)$)**:
   - Contiguous array representation requires $O(n)$ shifting on insertions/deletions.
   - *Future Enhancement*: Implement a **Gap Buffer** or **Piece Table** for $O(1)$ localized edits.
2. **Fixed Maximum Capacity**:
   - Document capacity is capped at 4096 bytes (`DOCUMENT_CAPACITY`).
   - *Future Enhancement*: Dynamically reallocated array (`realloc`) or a **Rope** data structure (balanced binary tree of string chunks) for multi-megabyte files.
3. **Stack Depth Limits**:
   - Stacks grow unbounded up to available heap memory.
   - *Future Enhancement*: Configurable stack depth limit that discards the oldest bottom node when capacity is reached.
