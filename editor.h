#ifndef EDITOR_H
#define EDITOR_H

#include <stddef.h>
#include <stdbool.h>
#include "stack.h"

/**
 * @brief Maximum capacity of the document buffer in bytes.
 *
 * Buffer stores up to 4095 characters plus 1 null terminator byte.
 */
#define DOCUMENT_CAPACITY 4096

/**
 * @brief Save/modification status of the current document.
 */
typedef enum {
    DOC_NEW,        /* Document created but not yet modified or saved */
    DOC_SAVED,      /* Document synchronized with saved file */
    DOC_MODIFIED    /* Document has unsaved changes */
} DocumentStatus;

/**
 * @brief Text Editor structure.
 *
 * - document: Contiguous character buffer representing the text content.
 * - length: Current number of characters stored in the document.
 * - undoStack: Linked-list stack holding past operations available to undo.
 * - redoStack: Linked-list stack holding undone operations available to redo.
 * - status: Current save/modification state (New, Saved, Modified).
 * - filename: Last associated filename used for save/load.
 */
typedef struct {
    char document[DOCUMENT_CAPACITY];
    size_t length;
    Stack undoStack;
    Stack redoStack;
    DocumentStatus status;
    char filename[256];
} TextEditor;

/**
 * @brief Initializes the editor, clearing document and history stacks.
 * @param editor Pointer to the TextEditor.
 */
void initEditor(TextEditor *editor);

/**
 * @brief Frees all allocated memory in history stacks and resets editor.
 * @param editor Pointer to the TextEditor.
 */
void freeEditor(TextEditor *editor);

/**
 * @brief Raw helper: Inserts text into document at pos without recording history.
 *
 * Shifts characters to the right using memmove.
 *
 * @param editor Pointer to the TextEditor.
 * @param pos Position to insert text at (0 <= pos <= length).
 * @param text Null-terminated string to insert.
 * @return true on success, false if pos is invalid or capacity exceeded.
 */
bool applyInsert(TextEditor *editor, size_t pos, const char *text);

/**
 * @brief Raw helper: Deletes characters from document without recording history.
 *
 * Shifts characters to the left using memmove.
 * Uses safe range validation preventing integer overflow.
 *
 * @param editor Pointer to the TextEditor.
 * @param pos Position to delete from (0 <= pos < length).
 * @param count Number of characters to delete.
 * @param out_deleted_text Optional buffer (must be at least count + 1 bytes) or NULL.
 * @return true on success, false if range is invalid.
 */
bool applyDelete(TextEditor *editor, size_t pos, size_t count, char *out_deleted_text);

/**
 * @brief User operation: Inserts text at pos and records operation on Undo Stack.
 *
 * Clears the Redo Stack after successful insertion and marks document as modified.
 *
 * @param editor Pointer to the TextEditor.
 * @param pos Position to insert text at.
 * @param text String to insert.
 * @return true on success, false on error.
 */
bool insertText(TextEditor *editor, size_t pos, const char *text);

/**
 * @brief User operation: Deletes text and records operation on Undo Stack.
 *
 * Uses safe range validation preventing integer overflow.
 * Clears the Redo Stack after successful deletion and marks document as modified.
 *
 * @param editor Pointer to the TextEditor.
 * @param pos Position to delete from.
 * @param count Number of characters to delete.
 * @return true on success, false on error.
 */
bool deleteText(TextEditor *editor, size_t pos, size_t count);

/**
 * @brief Reverts the most recent editing operation.
 *
 * Pops operation from Undo Stack, applies inverse action using raw helpers,
 * transfers ownership directly to Redo Stack without redundant memory allocation,
 * displays detailed feedback, and updates document status.
 *
 * @param editor Pointer to the TextEditor.
 * @return true on success, false if nothing to undo or on error.
 */
bool undo(TextEditor *editor);

/**
 * @brief Reapplies the most recently undone operation.
 *
 * Pops operation from Redo Stack, reapplies action using raw helpers,
 * transfers ownership directly back to Undo Stack without redundant allocation,
 * displays detailed feedback, and updates document status.
 *
 * @param editor Pointer to the TextEditor.
 * @return true on success, false if nothing to redo or on error.
 */
bool redo(TextEditor *editor);

/**
 * @brief Clears the entire document as an undoable deletion operation.
 *
 * Stores the full previous document in the Undo Stack so it can be undone.
 * Clears the Redo Stack and marks document as modified.
 *
 * @param editor Pointer to the TextEditor.
 * @return true on success, false on error.
 */
bool clearDocument(TextEditor *editor);

/**
 * @brief Displays the current document content.
 * @param editor Pointer to the TextEditor.
 */
void displayDocument(const TextEditor *editor);

/**
 * @brief Displays both Undo and Redo history stacks with visual LIFO markers.
 * @param editor Pointer to the TextEditor.
 */
void displayEditorHistory(const TextEditor *editor);

/**
 * @brief Displays comprehensive metrics and information about the document.
 * @param editor Pointer to the TextEditor.
 */
void displayDocumentInfo(const TextEditor *editor);

/**
 * @brief Calculates total word count in the document text.
 * @param text Input null-terminated string.
 * @return Number of words separated by whitespace.
 */
size_t getWordCount(const char *text);

/**
 * @brief Returns human-readable label for document status.
 * @param status DocumentStatus enum value.
 * @return "New", "Saved", or "Modified".
 */
const char *getDocumentStatusStr(DocumentStatus status);

#endif /* EDITOR_H */
