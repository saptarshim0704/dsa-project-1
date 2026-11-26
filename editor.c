#include "editor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

void initEditor(TextEditor *editor) {
    if (editor == NULL) {
        return;
    }
    editor->document[0] = '\0';
    editor->length = 0;
    editor->status = DOC_NEW;
    editor->filename[0] = '\0';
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
    editor->status = DOC_NEW;
    editor->filename[0] = '\0';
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

    /*
     * Safe range validation preventing integer overflow:
     * - pos must be strictly less than editor->length (character must exist).
     * - count must not exceed remaining characters (editor->length - pos).
     */
    if (pos >= editor->length || count > editor->length - pos) {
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
        /* Empty insertion is a safe no-op */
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

    /* Any new edit invalidates redo history and marks document modified */
    clearStack(&editor->redoStack);
    editor->status = DOC_MODIFIED;

    return true;
}

bool deleteText(TextEditor *editor, size_t pos, size_t count) {
    if (editor == NULL) {
        return false;
    }

    if (count == 0) {
        return true;
    }

    /*
     * Safe range validation preventing integer overflow:
     */
    if (pos >= editor->length) {
        printf("Error: Invalid position %zu. Document length is %zu.\n", pos, editor->length);
        return false;
    }

    if (count > editor->length - pos) {
        printf("Error: Deletion count %zu exceeds available characters from position %zu (remaining: %zu).\n",
               count, pos, editor->length - pos);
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
    if (!pushAdopt(&editor->undoStack, OP_DELETE, deletedText, pos)) {
        free(deletedText);
        printf("Error: Memory allocation failed for undo history.\n");
        return false;
    }

    /* Apply deletion */
    applyDelete(editor, pos, count, NULL);

    /* Any new edit invalidates redo history and marks document modified */
    clearStack(&editor->redoStack);
    editor->status = DOC_MODIFIED;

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
        pushAdopt(&editor->undoStack, type, text, pos);
        return false;
    }

    /*
     * Push the undone operation onto Redo Stack.
     * Use pushAdopt to transfer ownership of 'text' directly without redundant allocation!
     */
    if (!pushAdopt(&editor->redoStack, type, text, pos)) {
        /* Revert document modification and restore to undo stack */
        if (type == OP_INSERT) {
            applyInsert(editor, pos, text);
        } else {
            applyDelete(editor, pos, strlen(text), NULL);
        }
        pushAdopt(&editor->undoStack, type, text, pos);
        printf("Error: Memory allocation failed during undo.\n");
        return false;
    }

    editor->status = DOC_MODIFIED;

    /* Clear, readable user feedback */
    printf("\n========== UNDO ==========\n\n");
    printf("Last operation:\n");
    printf("Operation Type: %s\n", (type == OP_INSERT) ? "INSERT" : "DELETE");
    printf("Affected Text : \"%s\"\n", text);
    printf("Position      : %zu\n\n", pos);
    printf("Undo completed successfully.\n\n");
    printf("Updated document:\n");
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
        pushAdopt(&editor->redoStack, type, text, pos);
        return false;
    }

    /*
     * Push re-applied operation back onto Undo Stack.
     * Adopt 'text' without redundant allocation.
     */
    if (!pushAdopt(&editor->undoStack, type, text, pos)) {
        /* Revert document edit and restore to redo stack */
        if (type == OP_INSERT) {
            applyDelete(editor, pos, strlen(text), NULL);
        } else {
            applyInsert(editor, pos, text);
        }
        pushAdopt(&editor->redoStack, type, text, pos);
        printf("Error: Memory allocation failed during redo.\n");
        return false;
    }

    editor->status = DOC_MODIFIED;

    /* Clear, readable user feedback */
    printf("\n========== REDO ==========\n\n");
    printf("Restoring previous operation...\n\n");
    printf("Redo completed successfully.\n\n");
    printf("Updated document:\n");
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
    printf("\n========== EDITING HISTORY ==========\n\n");

    displayHistory(&editor->undoStack, "UNDO STACK");
    if (!isEmpty(&editor->undoStack)) {
        const StackNode *nextUndo = editor->undoStack.top;
        printf("Next Undo will revert: %s \"%s\" at position %zu\n\n",
               (nextUndo->type == OP_INSERT) ? "Insert" : "Delete",
               nextUndo->text, nextUndo->position);
    } else {
        printf("Next Undo: None (Undo stack is empty)\n\n");
    }

    displayHistory(&editor->redoStack, "REDO STACK");
    if (!isEmpty(&editor->redoStack)) {
        const StackNode *nextRedo = editor->redoStack.top;
        printf("Next Redo will reapply: %s \"%s\" at position %zu\n\n",
               (nextRedo->type == OP_INSERT) ? "Insert" : "Delete",
               nextRedo->text, nextRedo->position);
    } else {
        printf("Next Redo: None (Redo stack is empty)\n\n");
    }

    printf("=====================================\n\n");
}

size_t getWordCount(const char *text) {
    if (text == NULL) {
        return 0;
    }

    size_t count = 0;
    bool inWord = false;

    for (size_t i = 0; text[i] != '\0'; i++) {
        if (!isspace((unsigned char)text[i])) {
            if (!inWord) {
                inWord = true;
                count++;
            }
        } else {
            inWord = false;
        }
    }

    return count;
}

const char *getDocumentStatusStr(DocumentStatus status) {
    switch (status) {
        case DOC_NEW:
            return "New";
        case DOC_SAVED:
            return "Saved";
        case DOC_MODIFIED:
            return "Modified";
        default:
            return "Unknown";
    }
}

void displayDocumentInfo(const TextEditor *editor) {
    if (editor == NULL) {
        return;
    }

    printf("\n========== DOCUMENT INFORMATION ==========\n");
    printf("Content                 : ");
    if (editor->length == 0) {
        printf("(empty)\n");
    } else {
        printf("\"%s\"\n", editor->document);
    }
    printf("Total Characters        : %zu\n", editor->length);
    printf("Total Words             : %zu\n", getWordCount(editor->document));
    printf("Document Capacity       : %d characters\n", DOCUMENT_CAPACITY - 1);
    printf("Remaining Capacity      : %zu characters\n",
           (DOCUMENT_CAPACITY - 1 >= editor->length) ? ((DOCUMENT_CAPACITY - 1) - editor->length) : 0);
    printf("Undo History Count      : %zu\n", editor->undoStack.size);
    printf("Redo History Count      : %zu\n", editor->redoStack.size);
    printf("Current Save Status     : %s\n", getDocumentStatusStr(editor->status));
    if (editor->filename[0] != '\0') {
        printf("Associated File         : %s\n", editor->filename);
    }
    printf("==========================================\n\n");
}
