#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

#include "stack.h"
#include "editor.h"
#include "fileio.h"

#define INPUT_BUFFER_SIZE 8192

/**
 * @brief Displays the help menu with all available commands and descriptions.
 */
static void printHelp(void) {
    printf("\n================ Available Commands ================\n");
    printf("  insert <pos> <text>  : Insert text at specified position\n");
    printf("  delete <pos> <count> : Delete <count> characters from <pos>\n");
    printf("  undo                 : Undo the most recent operation\n");
    printf("  redo                 : Redo the most recently undone operation\n");
    printf("  show                 : Display current document content\n");
    printf("  history              : Display Undo and Redo stacks\n");
    printf("  clear                : Clear the document (undoable)\n");
    printf("  save <file>          : Save document to specified file\n");
    printf("  load <file>          : Load document from specified file\n");
    printf("  help                 : Display this help message\n");
    printf("  quit                 : Exit the application\n");
    printf("====================================================\n\n");
}

/**
 * @brief Trims leading and trailing whitespace from a string in-place.
 * @param str Input string.
 * @return Pointer to first non-whitespace character.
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
 * @brief Extracts the next whitespace-delimited word from *cursor.
 * Advances *cursor past the word and any trailing whitespace.
 *
 * @param cursor Pointer to string pointer.
 * @param dest Output buffer for the extracted word.
 * @param destSize Maximum size of dest buffer.
 * @return true if a word was found and extracted, false otherwise.
 */
static bool getNextToken(char **cursor, char *dest, size_t destSize) {
    if (cursor == NULL || *cursor == NULL || dest == NULL || destSize == 0) {
        return false;
    }

    char *p = *cursor;
    while (*p && isspace((unsigned char)*p)) {
        p++;
    }

    if (*p == '\0') {
        *cursor = p;
        return false;
    }

    size_t i = 0;
    while (*p && !isspace((unsigned char)*p)) {
        if (i + 1 < destSize) {
            dest[i++] = *p;
        }
        p++;
    }
    dest[i] = '\0';

    *cursor = p;
    return true;
}

/**
 * @brief Parses a non-negative integer from a string with full error checking.
 *
 * @param str The string representation of number.
 * @param outVal Output pointer for parsed value.
 * @return true on success, false if malformed or negative.
 */
static bool parseNonNegativeInt(const char *str, size_t *outVal) {
    if (str == NULL || *str == '\0' || outVal == NULL) {
        return false;
    }

    /* Check for leading negative sign */
    const char *p = str;
    while (isspace((unsigned char)*p)) p++;
    if (*p == '-') {
        return false;
    }

    char *endptr = NULL;
    errno = 0;
    unsigned long val = strtoul(p, &endptr, 10);

    if (p == endptr || errno == ERANGE) {
        return false;
    }

    /* Ensure no trailing non-whitespace garbage exists */
    while (*endptr != '\0') {
        if (!isspace((unsigned char)*endptr)) {
            return false;
        }
        endptr++;
    }

    *outVal = (size_t)val;
    return true;
}

/**
 * @brief Parses text for insert command, handling both raw text and quoted text.
 *
 * If the text begins with a double quote '"', matches to the ending quote.
 * Otherwise, uses the remainder of the line, preserving internal spaces.
 *
 * @param raw Input pointer positioned right after position argument.
 * @param outBuffer Output buffer for text.
 * @param bufferSize Capacity of outBuffer.
 * @return true on successful parsing, false if empty or malformed quotes.
 */
static bool parseInsertText(const char *raw, char *outBuffer, size_t bufferSize) {
    if (raw == NULL || outBuffer == NULL || bufferSize == 0) {
        return false;
    }

    /*
     * The cursor is right after the position token.
     * Skip exactly ONE whitespace character if present (the delimiter),
     * so that any intentional leading space in the text is preserved!
     */
    const char *p = raw;
    if (*p == ' ' || *p == '\t') {
        p++;
    }

    /* Check if quoted */
    if (*p == '"') {
        p++; /* Skip opening quote */
        size_t i = 0;
        while (*p && *p != '"') {
            if (i + 1 < bufferSize) {
                outBuffer[i++] = *p;
            }
            p++;
        }
        if (*p != '"') {
            /* Missing closing quote */
            printf("Error: Missing closing quote for insert text.\n");
            return false;
        }
        outBuffer[i] = '\0';
        return true;
    }

    /* Unquoted text: copy up to newline / end of string */
    size_t i = 0;
    while (*p && *p != '\r' && *p != '\n') {
        if (i + 1 < bufferSize) {
            outBuffer[i++] = *p;
        }
        p++;
    }
    outBuffer[i] = '\0';
    return true;
}

/**
 * @brief Main execution loop.
 */
int main(void) {
    TextEditor editor;
    initEditor(&editor);

    char inputBuffer[INPUT_BUFFER_SIZE];
    char command[64];
    char arg1[128];
    char arg2[128];
    char textBuffer[DOCUMENT_CAPACITY + 128];

    printf("====================================================\n");
    printf("   Undo-Redo Text Editor using Stack (C11)\n");
    printf("   Type 'help' for command list, 'quit' to exit.\n");
    printf("====================================================\n");

    displayDocument(&editor);

    while (1) {
        printf("editor> ");
        fflush(stdout);

        if (fgets(inputBuffer, sizeof(inputBuffer), stdin) == NULL) {
            /* EOF encountered */
            printf("\nExiting editor...\n");
            break;
        }

        /* Remove trailing newline characters */
        inputBuffer[strcspn(inputBuffer, "\r\n")] = '\0';

        char *cursor = inputBuffer;
        if (!getNextToken(&cursor, command, sizeof(command))) {
            /* Empty line entered */
            continue;
        }

        /* Convert command to lower-case for case-insensitivity */
        for (size_t i = 0; command[i]; i++) {
            command[i] = (char)tolower((unsigned char)command[i]);
        }

        if (strcmp(command, "insert") == 0) {
            if (!getNextToken(&cursor, arg1, sizeof(arg1))) {
                printf("Error: Missing arguments. Usage: insert <pos> <text>\n");
                continue;
            }

            size_t pos = 0;
            if (!parseNonNegativeInt(arg1, &pos)) {
                printf("Error: Invalid position '%s'. Must be a non-negative integer.\n", arg1);
                continue;
            }

            if (!parseInsertText(cursor, textBuffer, sizeof(textBuffer))) {
                continue;
            }

            if (insertText(&editor, pos, textBuffer)) {
                displayDocument(&editor);
            }
        } else if (strcmp(command, "delete") == 0) {
            if (!getNextToken(&cursor, arg1, sizeof(arg1)) ||
                !getNextToken(&cursor, arg2, sizeof(arg2))) {
                printf("Error: Missing arguments. Usage: delete <pos> <count>\n");
                continue;
            }

            size_t pos = 0;
            size_t count = 0;
            if (!parseNonNegativeInt(arg1, &pos) || !parseNonNegativeInt(arg2, &count)) {
                printf("Error: Invalid numerical arguments for delete. Usage: delete <pos> <count>\n");
                continue;
            }

            if (deleteText(&editor, pos, count)) {
                displayDocument(&editor);
            }
        } else if (strcmp(command, "undo") == 0) {
            undo(&editor);
        } else if (strcmp(command, "redo") == 0) {
            redo(&editor);
        } else if (strcmp(command, "show") == 0) {
            displayDocument(&editor);
        } else if (strcmp(command, "history") == 0) {
            displayEditorHistory(&editor);
        } else if (strcmp(command, "clear") == 0) {
            if (clearDocument(&editor)) {
                displayDocument(&editor);
            }
        } else if (strcmp(command, "save") == 0) {
            char *filename = trimWhitespace(cursor);
            if (filename == NULL || *filename == '\0') {
                printf("Error: Missing filename. Usage: save <filename>\n");
                continue;
            }
            /* Remove optional quotes around filename */
            if (*filename == '"') {
                filename++;
                char *endQ = strchr(filename, '"');
                if (endQ) *endQ = '\0';
            }
            saveDocument(&editor, filename);
        } else if (strcmp(command, "load") == 0) {
            char *filename = trimWhitespace(cursor);
            if (filename == NULL || *filename == '\0') {
                printf("Error: Missing filename. Usage: load <filename>\n");
                continue;
            }
            if (*filename == '"') {
                filename++;
                char *endQ = strchr(filename, '"');
                if (endQ) *endQ = '\0';
            }
            loadDocument(&editor, filename);
        } else if (strcmp(command, "help") == 0) {
            printHelp();
        } else if (strcmp(command, "quit") == 0 || strcmp(command, "exit") == 0) {
            printf("Exiting editor...\n");
            break;
        } else {
            printf("Unknown command: '%s'. Type 'help' for available commands.\n", command);
        }
    }

    freeEditor(&editor);
    return 0;
}
