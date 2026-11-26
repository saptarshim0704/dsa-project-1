#ifndef STACK_H
#define STACK_H

#include <stddef.h>
#include <stdbool.h>

/**
 * @brief Operation types supported by the Undo-Redo system.
 *
 * OP_INSERT: Text was inserted at a specified position.
 * OP_DELETE: Text was deleted from a specified position.
 */
typedef enum {
    OP_INSERT,
    OP_DELETE
} OperationType;

/**
 * @brief Node structure for the linked-list implementation of Stack.
 *
 * Each node represents an editing operation.
 * - type: OP_INSERT or OP_DELETE.
 * - text: Dynamically allocated string containing the inserted or deleted characters.
 * - position: Index in the document where the operation took place.
 * - next: Pointer to the next node down the stack (towards the bottom).
 */
typedef struct StackNode {
    OperationType type;
    char *text;
    size_t position;
    struct StackNode *next;
} StackNode;

/**
 * @brief Stack control structure.
 *
 * - top: Pointer to the topmost node of the stack (LIFO access point).
 * - size: Current number of elements stored in the stack.
 */
typedef struct {
    StackNode *top;
    size_t size;
} Stack;

/**
 * @brief Initializes a stack to an empty state.
 * @param s Pointer to the Stack structure.
 */
void initializeStack(Stack *s);

/**
 * @brief Pushes a new operation onto the top of the stack.
 *
 * Allocates a new StackNode and dynamically allocates memory for a duplicate
 * of the operation text.
 *
 * @param s Pointer to the Stack.
 * @param type Operation type (OP_INSERT or OP_DELETE).
 * @param text The string affected by this operation (duplicated internally).
 * @param position Document index where the operation occurred.
 * @return true on successful push, false if memory allocation fails or arguments are invalid.
 */
bool push(Stack *s, OperationType type, const char *text, size_t position);

/**
 * @brief Pushes an operation by adopting an existing heap-allocated text pointer.
 *
 * Avoids redundant memory allocation when transferring operations between
 * Undo and Redo stacks. On success, the stack takes ownership of `text`.
 * On failure, ownership remains with the caller.
 *
 * @param s Pointer to the Stack.
 * @param type Operation type (OP_INSERT or OP_DELETE).
 * @param text Dynamically allocated string (ownership transferred to stack on success).
 * @param position Document index where the operation occurred.
 * @return true on successful push, false if memory allocation for node fails.
 */
bool pushAdopt(Stack *s, OperationType type, char *text, size_t position);

/**
 * @brief Pops the top operation from the stack.
 *
 * MEMORY OWNERSHIP:
 * This function frees the StackNode container itself, but TRANSFERS OWNERSHIP
 * of the dynamically allocated string (*text) to the caller. The caller is
 * strictly responsible for freeing (*text) when it is no longer needed.
 *
 * @param s Pointer to the Stack.
 * @param type Output pointer to receive the operation type.
 * @param text Output pointer to receive the allocated text string pointer.
 * @param position Output pointer to receive the operation position.
 * @return true if an element was popped, false if the stack was empty or arguments invalid.
 */
bool pop(Stack *s, OperationType *type, char **text, size_t *position);

/**
 * @brief Checks whether the stack contains any elements.
 * @param s Pointer to the Stack.
 * @return true if empty or NULL, false otherwise.
 */
bool isEmpty(const Stack *s);

/**
 * @brief Clears and deallocates all nodes and their text in the stack.
 *
 * Resets the stack to an empty state with top = NULL and size = 0.
 *
 * @param s Pointer to the Stack.
 */
void clearStack(Stack *s);

/**
 * @brief Prints the contents of the stack from top to bottom.
 *
 * Displays operation type, position, and affected text for each node.
 * Clearly emphasizes that the top element represents the next operation
 * to be processed in LIFO order.
 *
 * @param s Pointer to the Stack.
 * @param stackName Label to display in the header (e.g. "Undo Stack").
 */
void displayHistory(const Stack *s, const char *stackName);

#endif /* STACK_H */
