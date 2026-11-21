#include "stack.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void initializeStack(Stack *s) {
    if (s != NULL) {
        s->top = NULL;
        s->size = 0;
    }
}

bool push(Stack *s, OperationType type, const char *text, size_t position) {
    if (s == NULL || text == NULL) {
        return false;
    }

    /* Allocate node */
    StackNode *node = (StackNode *)malloc(sizeof(StackNode));
    if (node == NULL) {
        return false;
    }

    /* Allocate memory for text copy */
    size_t len = strlen(text);
    node->text = (char *)malloc(len + 1);
    if (node->text == NULL) {
        free(node);
        return false;
    }

    memcpy(node->text, text, len + 1);
    node->type = type;
    node->position = position;

    /* Push onto linked list (at top) */
    node->next = s->top;
    s->top = node;
    s->size++;

    return true;
}

bool pop(Stack *s, OperationType *type, char **text, size_t *position) {
    if (s == NULL || s->top == NULL) {
        return false;
    }

    StackNode *node = s->top;
    s->top = node->next;
    s->size--;

    if (type != NULL) {
        *type = node->type;
    }

    /* Transfer ownership of the text buffer to the caller */
    if (text != NULL) {
        *text = node->text;
    } else {
        /* If caller passed NULL, prevent memory leak by freeing */
        free(node->text);
    }

    if (position != NULL) {
        *position = node->position;
    }

    /* Free the container node; text remains alive with caller */
    free(node);

    return true;
}

bool isEmpty(const Stack *s) {
    return (s == NULL || s->top == NULL);
}

void clearStack(Stack *s) {
    if (s == NULL) {
        return;
    }

    StackNode *current = s->top;
    while (current != NULL) {
        StackNode *next = current->next;
        free(current->text);
        free(current);
        current = next;
    }

    s->top = NULL;
    s->size = 0;
}

void displayHistory(const Stack *s, const char *stackName) {
    const char *title = (stackName != NULL) ? stackName : "Stack";
    printf("--- %s (Total operations: %zu) ---\n", title, (s != NULL) ? s->size : 0);

    if (s == NULL || s->top == NULL) {
        printf("  (Empty - no operations)\n\n");
        return;
    }

    printf("  [TOP OF STACK - Next operation to be processed]\n");
    const StackNode *curr = s->top;
    size_t step = 1;
    while (curr != NULL) {
        const char *typeStr = (curr->type == OP_INSERT) ? "INSERT" : "DELETE";
        printf("  %zu. %s at position %zu: \"%s\"\n",
               step++, typeStr, curr->position, curr->text);
        curr = curr->next;
    }
    printf("  [BOTTOM OF STACK]\n\n");
}
