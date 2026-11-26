#include "fileio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

bool saveDocument(TextEditor *editor, const char *filename) {
    if (editor == NULL || filename == NULL || strlen(filename) == 0) {
        printf("Error: Invalid argument for saving document.\n");
        return false;
    }

    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        printf("Error: Could not open file '%s' for writing: %s\n",
               filename, strerror(errno));
        return false;
    }

    if (editor->length > 0) {
        size_t written = fwrite(editor->document, 1, editor->length, fp);
        if (written != editor->length) {
            printf("Error: Failed to write complete document to '%s': %s\n",
                   filename, strerror(errno));
            fclose(fp);
            return false;
        }
    }

    if (fclose(fp) != 0) {
        printf("Error: Failed to close file '%s': %s\n",
               filename, strerror(errno));
        return false;
    }

    editor->status = DOC_SAVED;
    strncpy(editor->filename, filename, sizeof(editor->filename) - 1);
    editor->filename[sizeof(editor->filename) - 1] = '\0';

    printf("Document successfully saved to '%s' (%zu bytes).\n",
           filename, editor->length);
    return true;
}

bool loadDocument(TextEditor *editor, const char *filename) {
    if (editor == NULL || filename == NULL || strlen(filename) == 0) {
        printf("Error: Invalid argument for loading document.\n");
        return false;
    }

    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("Error: Could not open file '%s' for reading: %s\n",
               filename, strerror(errno));
        return false;
    }

    /* Temporary buffer to prevent modifying document on partial/failing read */
    char tempBuffer[DOCUMENT_CAPACITY];
    size_t totalRead = 0;
    int ch;

    while ((ch = fgetc(fp)) != EOF) {
        if (totalRead >= DOCUMENT_CAPACITY - 1) {
            printf("Error: File '%s' exceeds maximum document capacity (%d bytes). Loading aborted without truncation.\n",
                   filename, DOCUMENT_CAPACITY - 1);
            fclose(fp);
            return false;
        }
        tempBuffer[totalRead++] = (char)ch;
    }

    if (ferror(fp)) {
        printf("Error: File read error encountered while reading '%s': %s\n",
               filename, strerror(errno));
        fclose(fp);
        return false;
    }

    fclose(fp);
    tempBuffer[totalRead] = '\0';

    /*
     * Per requirements:
     * Loading a new document must clear both undo and redo histories.
     */
    clearStack(&editor->undoStack);
    clearStack(&editor->redoStack);

    memcpy(editor->document, tempBuffer, totalRead + 1);
    editor->length = totalRead;
    editor->status = DOC_SAVED;
    strncpy(editor->filename, filename, sizeof(editor->filename) - 1);
    editor->filename[sizeof(editor->filename) - 1] = '\0';

    printf("Document successfully loaded from '%s' (%zu characters). History cleared.\n",
           filename, editor->length);
    displayDocument(editor);

    return true;
}
