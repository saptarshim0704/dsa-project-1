#ifndef FILEIO_H
#define FILEIO_H

#include <stdbool.h>
#include "editor.h"

/**
 * @brief Saves the current document text to the specified file.
 *
 * Validates the editor and file path, opens the file for writing,
 * writes the document content, reports success or error, and
 * updates editor status to DOC_SAVED on success.
 *
 * @param editor Pointer to the TextEditor.
 * @param filename Target file path.
 * @return true on success, false on error.
 */
bool saveDocument(TextEditor *editor, const char *filename);

/**
 * @brief Loads document content from the specified file into the editor.
 *
 * Validates file existence and verifies that the file size does not
 * exceed document capacity. Loading aborts safely without corrupting the
 * existing document if capacity would be exceeded.
 *
 * On successful load, clears both Undo and Redo histories and marks
 * the document status as DOC_SAVED.
 *
 * @param editor Pointer to the TextEditor.
 * @param filename Source file path.
 * @return true on success, false on error.
 */
bool loadDocument(TextEditor *editor, const char *filename);

#endif /* FILEIO_H */
