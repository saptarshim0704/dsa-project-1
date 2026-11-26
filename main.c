#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <stdbool.h>

#include "stack.h"
#include "editor.h"
#include "fileio.h"

#define INPUT_BUFFER_SIZE 8192

/**
 * @brief Reads a line of text safely from stdin into buffer.
 *
 * Removes trailing newline characters and drains stdin if the line
 * exceeds buffer capacity to prevent residual characters from corrupting
 * subsequent inputs.
 *
 * @param buffer Output char buffer.
 * @param size Maximum size of output buffer.
 * @return true if a line was successfully read, false on EOF or error.
 */
static bool readLineSafe(char *buffer, size_t size) {
    if (buffer == NULL || size == 0) {
        return false;
    }

    if (fgets(buffer, (int)size, stdin) == NULL) {
        return false;
    }

    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
        if (len > 1 && buffer[len - 2] == '\r') {
            buffer[len - 2] = '\0';
        }
    } else if (len == size - 1) {
        /* Line was longer than buffer; discard remaining characters until newline or EOF */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* drain */
        }
    }

    return true;
}

/**
 * @brief Trims leading and trailing whitespace from string in-place.
 */
static char *trimWhitespace(char *str) {
    if (str == NULL) return NULL;
    while (isspace((unsigned char)*str)) {
        str++;
    }
    if (*str == '\0') {
        return str;
    }
    char *end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) {
        *end = '\0';
        end--;
    }
    return str;
}

/**
 * @brief Safely parses an integer within [minVal, maxVal] from user input.
 *
 * Handles non-numeric characters, overflow, underflow, and negative values safely.
 *
 * @param outVal Output pointer for parsed value.
 * @param minVal Minimum valid value.
 * @param maxVal Maximum valid value.
 * @return true on success, false if malformed or out of range.
 */
static bool parseMenuChoice(int *outVal, int minVal, int maxVal) {
    char buf[128];
    if (!readLineSafe(buf, sizeof(buf))) {
        return false;
    }

    char *trimmed = trimWhitespace(buf);
    if (trimmed == NULL || *trimmed == '\0') {
        return false;
    }

    char *endptr = NULL;
    errno = 0;
    long val = strtol(trimmed, &endptr, 10);

    if (trimmed == endptr || errno == ERANGE) {
        return false;
    }

    while (*endptr != '\0') {
        if (!isspace((unsigned char)*endptr)) {
            return false;
        }
        endptr++;
    }

    if (val < minVal || val > maxVal) {
        return false;
    }

    *outVal = (int)val;
    return true;
}

/**
 * @brief Safely parses a non-negative size_t value within [0, maxVal].
 */
static bool parseSizeT(size_t *outVal, size_t maxVal, const char *prompt) {
    char buf[128];
    while (1) {
        printf("%s", prompt);
        fflush(stdout);

        if (!readLineSafe(buf, sizeof(buf))) {
            return false;
        }

        char *trimmed = trimWhitespace(buf);
        if (trimmed == NULL || *trimmed == '\0') {
            printf("Error: Input cannot be empty. Please enter a valid number.\n");
            continue;
        }

        if (*trimmed == '-') {
            printf("Error: Value cannot be negative. Must be between 0 and %zu.\n", maxVal);
            continue;
        }

        char *endptr = NULL;
        errno = 0;
        unsigned long val = strtoul(trimmed, &endptr, 10);

        if (trimmed == endptr || errno == ERANGE) {
            printf("Error: Invalid numerical format or number too large.\n");
            continue;
        }

        while (*endptr != '\0') {
            if (!isspace((unsigned char)*endptr)) {
                break;
            }
            endptr++;
        }

        if (*endptr != '\0') {
            printf("Error: Invalid characters detected. Please enter numbers only.\n");
            continue;
        }

        if ((size_t)val > maxVal) {
            printf("Error: Value %lu exceeds maximum allowed (%zu).\n", val, maxVal);
            continue;
        }

        *outVal = (size_t)val;
        return true;
    }
}

/**
 * @brief Displays the main application banner and menu.
 */
static void displayMainMenu(const TextEditor *editor) {
    printf("\n=============================================\n");
    printf("       UNDO-REDO TEXT EDITOR\n");
    printf("       Stack-Based Text Editor in C\n");
    printf("=============================================\n\n");

    printf("DOCUMENT STATUS: %s", getDocumentStatusStr(editor->status));
    if (editor->filename[0] != '\0') {
        printf(" (%s)", editor->filename);
    }
    printf("\n\n");

    printf("---------------------------------------------\n");
    printf("              MAIN MENU\n");
    printf("---------------------------------------------\n\n");
    printf("1. Write / Insert Text\n");
    printf("2. Delete Text\n");

    if (isEmpty(&editor->undoStack)) {
        printf("3. Undo Last Action (Nothing to undo)\n");
    } else {
        printf("3. Undo Last Action (%zu operation%s available)\n",
               editor->undoStack.size, (editor->undoStack.size == 1) ? "" : "s");
    }

    if (isEmpty(&editor->redoStack)) {
        printf("4. Redo Last Action (Nothing to redo)\n");
    } else {
        printf("4. Redo Last Action (%zu operation%s available)\n",
               editor->redoStack.size, (editor->redoStack.size == 1) ? "" : "s");
    }

    printf("5. View Current Document\n");
    printf("6. View Editing History\n");
    printf("7. Save Document\n");
    printf("8. Load Document\n");
    printf("9. Clear Document\n");
    printf("10. Document Information\n");
    printf("11. Exit Application\n\n");
    printf("---------------------------------------------\n");
    printf("Enter your choice: ");
    fflush(stdout);
}

/**
 * @brief Interactive flow for Write / Insert Text (Menu Option 1).
 */
static void handleInsertMenu(TextEditor *editor) {
    printf("\n========== INSERT TEXT ==========\n\n");
    printf("Current document:\n");
    displayDocument(editor);
    printf("\nWhere would you like to insert text?\n\n");
    printf("1. At the beginning\n");
    printf("2. At the end\n");
    printf("3. At a specific position\n");
    printf("4. Back to main menu\n\n");
    printf("Enter choice (1-4): ");
    fflush(stdout);

    int choice = 0;
    if (!parseMenuChoice(&choice, 1, 4)) {
        printf("Invalid choice. Returning to main menu.\n");
        return;
    }

    if (choice == 4) {
        return;
    }

    size_t pos = 0;
    if (choice == 1) {
        pos = 0;
    } else if (choice == 2) {
        pos = editor->length;
    } else if (choice == 3) {
        printf("\nNote: Specific positions use zero-based indexing (0 = start of document, %zu = end).\n",
               editor->length);
        if (!parseSizeT(&pos, editor->length, "Enter insertion position: ")) {
            return;
        }
    }

    printf("\nEnter text:\n> ");
    fflush(stdout);

    char textBuffer[INPUT_BUFFER_SIZE];
    if (!readLineSafe(textBuffer, sizeof(textBuffer))) {
        return;
    }

    if (strlen(textBuffer) == 0) {
        printf("Notice: Empty text entered. No changes made.\n");
        return;
    }

    if (insertText(editor, pos, textBuffer)) {
        printf("\nSuccess: Text inserted successfully at position %zu.\n", pos);
        printf("Updated document:\n");
        displayDocument(editor);
    }
}

/**
 * @brief Interactive flow for Delete Text (Menu Option 2).
 */
static void handleDeleteMenu(TextEditor *editor) {
    printf("\n========== DELETE TEXT ==========\n\n");
    printf("Current document:\n");
    displayDocument(editor);

    if (editor->length == 0) {
        printf("\nDocument is already empty. Nothing to delete.\n");
        return;
    }

    printf("\n1. Delete from beginning\n");
    printf("2. Delete from a specific position\n");
    printf("3. Delete the entire document\n");
    printf("4. Back\n\n");
    printf("Enter choice (1-4): ");
    fflush(stdout);

    int choice = 0;
    if (!parseMenuChoice(&choice, 1, 4)) {
        printf("Invalid choice. Returning to main menu.\n");
        return;
    }

    if (choice == 4) {
        return;
    }

    size_t pos = 0;
    size_t count = 0;

    if (choice == 1) {
        pos = 0;
        if (!parseSizeT(&count, editor->length, "Enter number of characters to delete from beginning: ")) {
            return;
        }
    } else if (choice == 2) {
        printf("\nNote: Positions use zero-based indexing (0 to %zu).\n", editor->length - 1);
        if (!parseSizeT(&pos, editor->length - 1, "Enter starting position: ")) {
            return;
        }
        size_t maxAvailable = editor->length - pos;
        if (!parseSizeT(&count, maxAvailable, "Enter number of characters to delete: ")) {
            return;
        }
    } else if (choice == 3) {
        pos = 0;
        count = editor->length;
    }

    if (count == 0) {
        printf("Notice: 0 characters selected. No changes made.\n");
        return;
    }

    /* Preview affected text before deletion */
    char preview[128];
    size_t previewLen = (count < sizeof(preview) - 1) ? count : (sizeof(preview) - 4);
    memcpy(preview, editor->document + pos, previewLen);
    preview[previewLen] = '\0';
    if (count > previewLen) {
        strcat(preview, "...");
    }

    printf("\nYou are about to delete:\n\n\"%s\"\n\n", preview);
    printf("Confirm deletion?\n\n");
    printf("1. Yes\n");
    printf("2. No\n\n");
    printf("Enter choice (1-2): ");
    fflush(stdout);

    int confirm = 0;
    if (!parseMenuChoice(&confirm, 1, 2) || confirm != 1) {
        printf("Deletion cancelled. No changes made.\n");
        return;
    }

    if (deleteText(editor, pos, count)) {
        printf("\nSuccess: Deleted %zu character(s) successfully.\n", count);
        printf("Updated document:\n");
        displayDocument(editor);
    }
}

/**
 * @brief Saves changes if document was modified, giving user the option to save or discard.
 *
 * @param editor Pointer to TextEditor.
 * @return 1 = user saved or discarded (proceed), 0 = user cancelled operation.
 */
static int confirmUnsavedChanges(TextEditor *editor) {
    if (editor->status != DOC_MODIFIED) {
        return 1; /* Safe to proceed */
    }

    printf("\nWARNING: You have unsaved changes in the document!\n");
    printf("What would you like to do?\n\n");
    printf("1. Save changes\n");
    printf("2. Discard changes\n");
    printf("3. Cancel operation\n\n");
    printf("Enter choice (1-3): ");
    fflush(stdout);

    int choice = 0;
    if (!parseMenuChoice(&choice, 1, 3)) {
        printf("Invalid choice. Operation cancelled.\n");
        return 0;
    }

    if (choice == 1) {
        char filename[256];
        const char *defaultName = (editor->filename[0] != '\0') ? editor->filename : "document.txt";
        printf("Enter filename to save [default: %s]: ", defaultName);
        fflush(stdout);

        if (!readLineSafe(filename, sizeof(filename))) {
            return 0;
        }

        char *trimmed = trimWhitespace(filename);
        if (trimmed == NULL || *trimmed == '\0') {
            strncpy(filename, defaultName, sizeof(filename) - 1);
            filename[sizeof(filename) - 1] = '\0';
        } else {
            memmove(filename, trimmed, strlen(trimmed) + 1);
        }

        if (saveDocument(editor, filename)) {
            return 1;
        } else {
            printf("Error: Save failed. Operation cancelled.\n");
            return 0;
        }
    } else if (choice == 2) {
        return 1; /* Discard and proceed */
    } else {
        return 0; /* Cancel */
    }
}

/**
 * @brief Interactive flow for Save Document (Menu Option 7).
 */
static void handleSaveMenu(TextEditor *editor) {
    printf("\n========== SAVE DOCUMENT ==========\n\n");
    char filename[256];
    const char *defaultName = (editor->filename[0] != '\0') ? editor->filename : "document.txt";
    printf("Enter filename to save [default: %s]: ", defaultName);
    fflush(stdout);

    if (!readLineSafe(filename, sizeof(filename))) {
        return;
    }

    char *trimmed = trimWhitespace(filename);
    if (trimmed == NULL || *trimmed == '\0') {
        strncpy(filename, defaultName, sizeof(filename) - 1);
        filename[sizeof(filename) - 1] = '\0';
    } else {
        memmove(filename, trimmed, strlen(trimmed) + 1);
    }

    saveDocument(editor, filename);
}

/**
 * @brief Interactive flow for Load Document (Menu Option 8).
 */
static void handleLoadMenu(TextEditor *editor) {
    printf("\n========== LOAD DOCUMENT ==========\n\n");

    if (!confirmUnsavedChanges(editor)) {
        printf("Load operation cancelled.\n");
        return;
    }

    char filename[256];
    const char *defaultName = (editor->filename[0] != '\0') ? editor->filename : "document.txt";
    printf("Enter filename to load [default: %s]: ", defaultName);
    fflush(stdout);

    if (!readLineSafe(filename, sizeof(filename))) {
        return;
    }

    char *trimmed = trimWhitespace(filename);
    if (trimmed == NULL || *trimmed == '\0') {
        strncpy(filename, defaultName, sizeof(filename) - 1);
        filename[sizeof(filename) - 1] = '\0';
    } else {
        memmove(filename, trimmed, strlen(trimmed) + 1);
    }

    loadDocument(editor, filename);
}

/**
 * @brief Interactive flow for Clear Document (Menu Option 9).
 */
static void handleClearMenu(TextEditor *editor) {
    printf("\n========== CLEAR DOCUMENT ==========\n\n");
    if (editor->length == 0) {
        printf("Document is already empty.\n");
        return;
    }

    printf("Current document:\n");
    displayDocument(editor);
    printf("\nAre you sure you want to clear the entire document?\n");
    printf("(Note: This action will be recorded and can be undone)\n\n");
    printf("1. Yes, clear document\n");
    printf("2. No, cancel\n\n");
    printf("Enter choice (1-2): ");
    fflush(stdout);

    int choice = 0;
    if (!parseMenuChoice(&choice, 1, 2) || choice != 1) {
        printf("Clear operation cancelled.\n");
        return;
    }

    if (clearDocument(editor)) {
        printf("\nSuccess: Document cleared.\n");
        printf("Updated document:\n");
        displayDocument(editor);
    }
}

/**
 * @brief Main application entry point.
 */
int main(void) {
    TextEditor editor;
    initEditor(&editor);

    int choice = 0;
    bool running = true;

    while (running) {
        displayMainMenu(&editor);

        if (!parseMenuChoice(&choice, 1, 11)) {
            /* If EOF reached on input stream, exit cleanly */
            if (feof(stdin)) {
                printf("\nInput stream ended. Exiting editor...\n");
                break;
            }
            printf("\nInvalid selection. Please enter a number between 1 and 11.\n");
            continue;
        }

        switch (choice) {
            case 1:
                handleInsertMenu(&editor);
                break;
            case 2:
                handleDeleteMenu(&editor);
                break;
            case 3:
                undo(&editor);
                break;
            case 4:
                redo(&editor);
                break;
            case 5:
                printf("\n========== CURRENT DOCUMENT ==========\n\n");
                displayDocument(&editor);
                printf("\nLength: %zu / %d characters\n", editor.length, DOCUMENT_CAPACITY - 1);
                printf("======================================\n");
                break;
            case 6:
                displayEditorHistory(&editor);
                break;
            case 7:
                handleSaveMenu(&editor);
                break;
            case 8:
                handleLoadMenu(&editor);
                break;
            case 9:
                handleClearMenu(&editor);
                break;
            case 10:
                displayDocumentInfo(&editor);
                break;
            case 11:
                if (confirmUnsavedChanges(&editor)) {
                    printf("\nExiting Undo-Redo Text Editor. Goodbye!\n");
                    running = false;
                }
                break;
            default:
                printf("\nUnknown option selected.\n");
                break;
        }
    }

    freeEditor(&editor);
    return 0;
}
