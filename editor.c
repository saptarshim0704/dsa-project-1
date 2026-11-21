#include "editor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void initEditor(TextEditor *editor) {
    if (editor == NULL) {
        return;
    }
    editor->document[0] = '\0';
    editor->length = 0;
    initializeStack(&editor->undoStack);
    initializeStack(&editor->redoStack);
}

void freeEditor(TextEditor *editor) {
    if (editor == NULL) {
        return;
    }
    clearStack(&editor->undoStack);
    clearStack(&editor->redoStack);
    editor->document[0] = '\0';
    editor->length = 0;
}

bool applyInsert(TextEditor *editor, size_t pos, const char *text) {
    if (editor == NULL || text == NULL) {
        return false;
    }

    size_t textLen = strlen(text);
    if (textLen == 0) {
        return true;
    }

    /* Position check: insertion can happen anywhere from 0 to editor->length */
    if (pos > editor->length) {
        return false;
    }

    /* Capacity check: ensure document fits text plus null terminator */
    if (editor->length + textLen >= DOCUMENT_CAPACITY) {
        return false;
    }

    /* Shift characters from pos onwards to the right */
    size_t bytesToShift = editor->length - pos + 1; /* includes null terminator */
    memmove(editor->document + pos + textLen, editor->document + pos, bytesToShift);

    /* Copy inserted text into position */
    memcpy(editor->document + pos, text, textLen);

    editor->length += textLen;
    editor->document[editor->length] = '\0';

    return true;
}

bool applyDelete(TextEditor *editor, size_t pos, size_t count, char *out_deleted_text) {
    if (editor == NULL) {
        return false;
    }

    if (count == 0) {
        if (out_deleted_text != NULL) {
            out_deleted_text[0] = '\0';
        }
        return true;
    }

    /* Range check: cannot delete past document length */
    if (pos >= editor->length || pos + count > editor->length) {
        return false;
    }

    /* Copy deleted characters to output buffer if requested */
    if (out_deleted_text != NULL) {
        memcpy(out_deleted_text, editor->document + pos, count);
        out_deleted_text[count] = '\0';
    }

    /* Shift characters to the left */
    size_t bytesToShift = editor->length - (pos + count) + 1; /* includes null terminator */
    memmove(editor->document + pos, editor->document + pos + count, bytesToShift);

    editor->length -= count;
    editor->document[editor->length] = '\0';

    return true;
}

bool insertText(TextEditor *editor, size_t pos, const char *text) {
    if (editor == NULL || text == NULL) {
        return false;
    }

    size_t textLen = strlen(text);
    if (textLen == 0) {
        /* Empty insertion is a no-op */
        return true;
    }

    if (pos > editor->length) {
        printf("Error: Invalid position %zu. Document length is %zu.\n", pos, editor->length);
        return false;
    }

    if (editor->length + textLen >= DOCUMENT_CAPACITY) {
        printf("Error: Document capacity exceeded. Max capacity is %d characters.\n",
               DOCUMENT_CAPACITY - 1);
        return false;
    }

    /*
     * Record history first to ensure consistency:
     * If memory allocation for history fails, the document remains unchanged.
     */
    if (!push(&editor->undoStack, OP_INSERT, text, pos)) {
        printf("Error: Memory allocation failed for undo history.\n");
        return false;
    }

    /* Apply insertion */
    if (!applyInsert(editor, pos, text)) {
        /* Rollback history in case raw insert failed */
        OperationType discardedType;
        char *discardedText = NULL;
        size_t discardedPos;
        pop(&editor->undoStack, &discardedType, &discardedText, &discardedPos);
        free(discardedText);
        return false;
    }

    /* Any new edit invalidates redo history */
    clearStack(&editor->redoStack);

    return true;
}

bool deleteText(TextEditor *editor, size_t pos, size_t count) {
    if (editor == NULL) {
        return false;
    }

    if (count == 0) {
        return true;
    }

    if (pos >= editor->length) {
        printf("Error: Invalid position %zu. Document length is %zu.\n", pos, editor->length);
        return false;
    }

    if (pos + count > editor->length) {
        printf("Error: Deletion range [%zu, %zu) exceeds document length %zu.\n",
               pos, pos + count, editor->length);
        return false;
    }

    /* Extract the exact text being deleted */
    char *deletedText = (char *)malloc(count + 1);
    if (deletedText == NULL) {
        printf("Error: Memory allocation failed.\n");
        return false;
    }

    memcpy(deletedText, editor->document + pos, count);
    deletedText[count] = '\0';

    /* Record deletion operation on Undo Stack before modifying document */
    if (!push(&editor->undoStack, OP_DELETE, deletedText, pos)) {
        free(deletedText);
        printf("Error: Memory allocation failed for undo history.\n");
        return false;
    }

    free(deletedText);

    /* Apply deletion */
    applyDelete(editor, pos, count, NULL);

    /* Any new edit invalidates redo history */
    clearStack(&editor->redoStack);

    return true;
}

bool undo(TextEditor *editor) {
    if (editor == NULL) {
        return false;
    }

    if (isEmpty(&editor->undoStack)) {
        printf("Nothing to undo.\n");
        return false;
    }

    OperationType type;
    char *text = NULL;
    size_t pos = 0;

    /*
     * Pop most recent operation.
     * Note: pop transfers ownership of dynamically allocated 'text' to us.
     */
    if (!pop(&editor->undoStack, &type, &text, &pos)) {
        return false;
    }

    /* Apply inverse operation using raw helpers (no history recording) */
    bool success = false;
    if (type == OP_INSERT) {
        /* Inverse of INSERT is DELETE */
        size_t len = strlen(text);
        success = applyDelete(editor, pos, len, NULL);
    } else if (type == OP_DELETE) {
        /* Inverse of DELETE is INSERT */
        success = applyInsert(editor, pos, text);
    }

    if (!success) {
        /* Rollback: restore operation back to undo stack if apply failed */
        push(&editor->undoStack, type, text, pos);
        free(text);
        return false;
    }

    /*
     * Push the undone operation onto Redo Stack.
     * If pushing to redo fails, revert document edit and restore to undo stack.
     */
    if (!push(&editor->redoStack, type, text, pos)) {
        if (type == OP_INSERT) {
            applyInsert(editor, pos, text);
        } else {
            applyDelete(editor, pos, strlen(text), NULL);
        }
        push(&editor->undoStack, type, text, pos);
        free(text);
        printf("Error: Memory allocation failed during undo.\n");
        return false;
    }

    /* We are done with popped text; push created its own copy */
    free(text);

    displayDocument(editor);
    return true;
}

bool redo(TextEditor *editor) {
    if (editor == NULL) {
        return false;
    }

    if (isEmpty(&editor->redoStack)) {
        printf("Nothing to redo.\n");
        return false;
    }

    OperationType type;
    char *text = NULL;
    size_t pos = 0;

    /* Pop most recently undone operation */
    if (!pop(&editor->redoStack, &type, &text, &pos)) {
        return false;
    }

    /* Reapply original operation using raw helpers */
    bool success = false;
    if (type == OP_INSERT) {
        success = applyInsert(editor, pos, text);
    } else if (type == OP_DELETE) {
        size_t len = strlen(text);
        success = applyDelete(editor, pos, len, NULL);
    }

    if (!success) {
        /* Rollback: restore operation back to redo stack */
        push(&editor->redoStack, type, text, pos);
        free(text);
        return false;
    }

    /*
     * Push re-applied operation back onto Undo Stack.
     * If pushing to undo fails, revert document edit and restore to redo stack.
     */
    if (!push(&editor->undoStack, type, text, pos)) {
        if (type == OP_INSERT) {
            applyDelete(editor, pos, strlen(text), NULL);
        } else {
            applyInsert(editor, pos, text);
        }
        push(&editor->redoStack, type, text, pos);
        free(text);
        printf("Error: Memory allocation failed during redo.\n");
        return false;
    }

    /* Free caller-owned text */
    free(text);

    displayDocument(editor);
    return true;
}

bool clearDocument(TextEditor *editor) {
    if (editor == NULL) {
        return false;
    }

    if (editor->length == 0) {
        printf("Document is already empty.\n");
        return true;
    }

    /*
     * Clear is implemented as a full deletion from position 0.
     * This pushes the entire document content onto the Undo Stack,
     * allowing the clear operation to be undone and redone cleanly.
     */
    return deleteText(editor, 0, editor->length);
}

void displayDocument(const TextEditor *editor) {
    if (editor == NULL) {
        return;
    }

    if (editor->length == 0) {
        printf("Document: (empty)\n");
    } else {
        printf("Document: %s\n", editor->document);
    }
}

void displayEditorHistory(const TextEditor *editor) {
    if (editor == NULL) {
        return;
    }
    printf("\n================ EDIT HISTORY ================\n");
    displayHistory(&editor->undoStack, "Undo Stack");
    displayHistory(&editor->redoStack, "Redo Stack");
    printf("==============================================\n\n");
}
