#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <assert.h>

#include "stack.h"
#include "editor.h"
#include "fileio.h"

static int totalTests = 0;
static int passedTests = 0;

#define TEST_ASSERT(cond, msg) do { \
    totalTests++; \
    if (cond) { \
        passedTests++; \
        printf("  [PASS] %s\n", msg); \
    } else { \
        printf("  [FAIL] %s (Line %d)\n", msg, __LINE__); \
    } \
} while(0)

/* ========================================================================= */
/* 1. STACK UNIT TESTS                                                       */
/* ========================================================================= */
static void testStackOperations(void) {
    printf("\n--- Running Stack Unit Tests ---\n");
    Stack s;
    initializeStack(&s);

    TEST_ASSERT(isEmpty(&s), "New stack should be empty");
    TEST_ASSERT(s.size == 0, "New stack size should be 0");

    /* Test pop on empty stack */
    OperationType t;
    char *text = NULL;
    size_t pos = 0;
    TEST_ASSERT(!pop(&s, &t, &text, &pos), "Pop on empty stack should return false");

    /* Test push */
    bool pushOk = push(&s, OP_INSERT, "First", 0);
    TEST_ASSERT(pushOk, "Push 'First' at 0 should succeed");
    TEST_ASSERT(!isEmpty(&s), "Stack should not be empty after push");
    TEST_ASSERT(s.size == 1, "Stack size should be 1");

    pushOk = push(&s, OP_DELETE, "Second", 10);
    TEST_ASSERT(pushOk, "Push 'Second' at 10 should succeed");
    TEST_ASSERT(s.size == 2, "Stack size should be 2");

    /* Test LIFO order on pop */
    bool popOk = pop(&s, &t, &text, &pos);
    TEST_ASSERT(popOk, "Pop should succeed");
    TEST_ASSERT(t == OP_DELETE, "Popped operation should be OP_DELETE (LIFO)");
    TEST_ASSERT(pos == 10, "Popped position should be 10");
    TEST_ASSERT(text != NULL && strcmp(text, "Second") == 0, "Popped text should be 'Second'");
    free(text); /* Caller ownership verified */
    text = NULL;

    popOk = pop(&s, &t, &text, &pos);
    TEST_ASSERT(popOk, "Second pop should succeed");
    TEST_ASSERT(t == OP_INSERT, "Popped operation should be OP_INSERT");
    TEST_ASSERT(pos == 0, "Popped position should be 0");
    TEST_ASSERT(text != NULL && strcmp(text, "First") == 0, "Popped text should be 'First'");
    free(text);
    text = NULL;

    TEST_ASSERT(isEmpty(&s), "Stack should be empty after popping all elements");

    /* Test clearStack */
    push(&s, OP_INSERT, "A", 1);
    push(&s, OP_INSERT, "B", 2);
    push(&s, OP_DELETE, "C", 3);
    TEST_ASSERT(s.size == 3, "Stack size should be 3 before clear");
    clearStack(&s);
    TEST_ASSERT(isEmpty(&s), "Stack should be empty after clearStack");
    TEST_ASSERT(s.size == 0, "Stack size should be 0 after clearStack");
}

/* ========================================================================= */
/* 2. REQUIRED TEST SCENARIO (Section 8)                                     */
/* ========================================================================= */
static void testRequiredScenario(void) {
    printf("\n--- Running Section 8 Required Test Scenario ---\n");
    TextEditor ed;
    initEditor(&ed);

    /* 1. Insert "Hello" at position 0. Expected: Hello */
    bool ok = insertText(&ed, 0, "Hello");
    TEST_ASSERT(ok && strcmp(ed.document, "Hello") == 0, "Step 1: Insert 'Hello' at 0 -> 'Hello'");

    /* 2. Insert " World" at position 5. Expected: Hello World */
    ok = insertText(&ed, 5, " World");
    TEST_ASSERT(ok && strcmp(ed.document, "Hello World") == 0, "Step 2: Insert ' World' at 5 -> 'Hello World'");

    /* 3. Delete 6 characters from position 0. Expected: World */
    ok = deleteText(&ed, 0, 6);
    TEST_ASSERT(ok && strcmp(ed.document, "World") == 0, "Step 3: Delete 6 from 0 -> 'World'");

    /* 4. Undo. Expected: Hello World */
    ok = undo(&ed);
    TEST_ASSERT(ok && strcmp(ed.document, "Hello World") == 0, "Step 4: Undo -> 'Hello World'");

    /* 5. Undo. Expected: Hello */
    ok = undo(&ed);
    TEST_ASSERT(ok && strcmp(ed.document, "Hello") == 0, "Step 5: Undo -> 'Hello'");

    /* 6. Redo. Expected: Hello World */
    ok = redo(&ed);
    TEST_ASSERT(ok && strcmp(ed.document, "Hello World") == 0, "Step 6: Redo -> 'Hello World'");

    /* 7. Insert "X" at position 0. Expected: XHello World */
    ok = insertText(&ed, 0, "X");
    TEST_ASSERT(ok && strcmp(ed.document, "XHello World") == 0, "Step 7: Insert 'X' at 0 -> 'XHello World'");

    /* 8. Redo. Expected: Nothing to redo. */
    ok = redo(&ed);
    TEST_ASSERT(!ok && strcmp(ed.document, "XHello World") == 0, "Step 8: Redo -> Nothing to redo (redo cleared)");

    /* 9. Undo. Expected: Hello World */
    ok = undo(&ed);
    TEST_ASSERT(ok && strcmp(ed.document, "Hello World") == 0, "Step 9: Undo -> 'Hello World'");

    /* 10. Clear the document. Expected: Empty document */
    ok = clearDocument(&ed);
    TEST_ASSERT(ok && ed.length == 0 && strcmp(ed.document, "") == 0, "Step 10: Clear document -> Empty document");

    /* 11. Undo. Expected: Hello World */
    ok = undo(&ed);
    TEST_ASSERT(ok && strcmp(ed.document, "Hello World") == 0, "Step 11: Undo -> 'Hello World'");

    /* 12. Redo. Expected: Empty document */
    ok = redo(&ed);
    TEST_ASSERT(ok && ed.length == 0 && strcmp(ed.document, "") == 0, "Step 12: Redo -> Empty document");

    freeEditor(&ed);
}

/* ========================================================================= */
/* 3. SECTION 7 EDGE CASES TESTING                                           */
/* ========================================================================= */
static void testEdgeCases(void) {
    printf("\n--- Running Section 7 Edge Cases Tests ---\n");
    TextEditor ed;
    initEditor(&ed);

    /* Edge Case 1: Undo on empty stack */
    TEST_ASSERT(!undo(&ed), "Edge Case: Undo on empty stack returns false");

    /* Edge Case 2: Redo on empty stack */
    TEST_ASSERT(!redo(&ed), "Edge Case: Redo on empty stack returns false");

    /* Edge Case 3: Insert into empty document */
    TEST_ASSERT(insertText(&ed, 0, "Test"), "Edge Case: Insert into empty document");
    TEST_ASSERT(strcmp(ed.document, "Test") == 0, "Document should be 'Test'");

    /* Edge Case 4: Insert at beginning */
    TEST_ASSERT(insertText(&ed, 0, "Start_"), "Edge Case: Insert at beginning");
    TEST_ASSERT(strcmp(ed.document, "Start_Test") == 0, "Document should be 'Start_Test'");

    /* Edge Case 5: Insert at middle */
    TEST_ASSERT(insertText(&ed, 6, "Mid_"), "Edge Case: Insert at middle");
    TEST_ASSERT(strcmp(ed.document, "Start_Mid_Test") == 0, "Document should be 'Start_Mid_Test'");

    /* Edge Case 6: Insert at end */
    TEST_ASSERT(insertText(&ed, ed.length, "_End"), "Edge Case: Insert at end");
    TEST_ASSERT(strcmp(ed.document, "Start_Mid_Test_End") == 0, "Document should be 'Start_Mid_Test_End'");

    /* Edge Case 7: Delete from beginning */
    TEST_ASSERT(deleteText(&ed, 0, 6), "Edge Case: Delete from beginning");
    TEST_ASSERT(strcmp(ed.document, "Mid_Test_End") == 0, "Document should be 'Mid_Test_End'");

    /* Edge Case 8: Delete from middle */
    TEST_ASSERT(deleteText(&ed, 4, 5), "Edge Case: Delete from middle");
    TEST_ASSERT(strcmp(ed.document, "Mid_End") == 0, "Document should be 'Mid_End'");

    /* Edge Case 9: Delete from end */
    TEST_ASSERT(deleteText(&ed, 3, 4), "Edge Case: Delete from end");
    TEST_ASSERT(strcmp(ed.document, "Mid") == 0, "Document should be 'Mid'");

    /* Edge Case 10: Delete complete document */
    TEST_ASSERT(deleteText(&ed, 0, ed.length), "Edge Case: Delete complete document");
    TEST_ASSERT(ed.length == 0, "Document should be empty");

    /* Edge Case 11: Undo deletion */
    TEST_ASSERT(undo(&ed), "Edge Case: Undo deletion");
    TEST_ASSERT(strcmp(ed.document, "Mid") == 0, "Document restored to 'Mid'");

    /* Edge Case 12: Undo insertion (test on fresh setup) */
    freeEditor(&ed);
    initEditor(&ed);
    insertText(&ed, 0, "Original");
    insertText(&ed, 8, "+Added");
    TEST_ASSERT(undo(&ed), "Edge Case: Undo insertion");
    TEST_ASSERT(strcmp(ed.document, "Original") == 0, "Document reverted to 'Original'");

    /* Edge Case 13: Redo insertion */
    TEST_ASSERT(redo(&ed), "Edge Case: Redo insertion");
    TEST_ASSERT(strcmp(ed.document, "Original+Added") == 0, "Document redone to 'Original+Added'");

    /* Edge Case 14: Redo deletion */
    deleteText(&ed, 8, 6);
    undo(&ed);
    TEST_ASSERT(redo(&ed), "Edge Case: Redo deletion");
    TEST_ASSERT(strcmp(ed.document, "Original") == 0, "Document redone deletion to 'Original'");

    /* Edge Case 15 & 16: Multiple consecutive undo and redo */
    insertText(&ed, ed.length, "1");
    insertText(&ed, ed.length, "2");
    insertText(&ed, ed.length, "3");
    TEST_ASSERT(strcmp(ed.document, "Original123") == 0, "Doc has 'Original123'");
    TEST_ASSERT(undo(&ed) && undo(&ed) && undo(&ed), "Multiple consecutive undo");
    TEST_ASSERT(strcmp(ed.document, "Original") == 0, "Doc reverted to 'Original'");
    TEST_ASSERT(redo(&ed) && redo(&ed) && redo(&ed), "Multiple consecutive redo");
    TEST_ASSERT(strcmp(ed.document, "Original123") == 0, "Doc restored to 'Original123'");

    /* Edge Case 17: New insertion after undo clears redo */
    undo(&ed); /* undo "3" */
    insertText(&ed, ed.length, "X");
    TEST_ASSERT(isEmpty(&ed.redoStack), "New insertion after undo must clear redo stack");
    TEST_ASSERT(!redo(&ed), "Redo after new insertion must fail");

    /* Edge Case 18: New deletion after undo clears redo */
    undo(&ed); /* undo "X" */
    deleteText(&ed, ed.length - 1, 1); /* delete "2" */
    TEST_ASSERT(isEmpty(&ed.redoStack), "New deletion after undo must clear redo stack");
    TEST_ASSERT(!redo(&ed), "Redo after new deletion must fail");

    /* Edge Case 19 & 20: Clear followed by undo and redo */
    TEST_ASSERT(clearDocument(&ed), "Clear document");
    TEST_ASSERT(ed.length == 0, "Document is empty after clear");
    TEST_ASSERT(undo(&ed), "Undo after clear");
    TEST_ASSERT(ed.length > 0, "Document restored after undo clear");
    TEST_ASSERT(redo(&ed), "Redo after clear");
    TEST_ASSERT(ed.length == 0, "Document is empty again after redo clear");

    /* Edge Case 21: Invalid insertion positions */
    TEST_ASSERT(!insertText(&ed, 10, "Invalid"), "Insert at pos 10 into empty doc should fail");

    /* Edge Case 22: Invalid deletion ranges */
    insertText(&ed, 0, "Short");
    TEST_ASSERT(!deleteText(&ed, 10, 2), "Delete at pos 10 in length 5 should fail");
    TEST_ASSERT(!deleteText(&ed, 3, 10), "Delete count 10 from pos 3 should fail");

    /* Edge Case 23: Document capacity exceeded */
    char hugeText[DOCUMENT_CAPACITY + 10];
    memset(hugeText, 'A', DOCUMENT_CAPACITY + 5);
    hugeText[DOCUMENT_CAPACITY + 5] = '\0';
    TEST_ASSERT(!insertText(&ed, 0, hugeText), "Inserting text exceeding capacity should fail");

    /* Edge Case 24: Empty text insertion */
    size_t prevLen = ed.length;
    TEST_ASSERT(insertText(&ed, 0, ""), "Empty text insertion should succeed safely as no-op");
    TEST_ASSERT(ed.length == prevLen, "Document length unchanged after empty insertion");

    /* Edge Case 25: Clear already empty document */
    clearDocument(&ed);
    TEST_ASSERT(clearDocument(&ed), "Clearing already empty document handled gracefully");

    /* Edge Case 26 & 27: Save and reload document */
    freeEditor(&ed);
    initEditor(&ed);
    insertText(&ed, 0, "Hello, Persistent World!");
    TEST_ASSERT(saveDocument(&ed, "document.txt"), "Save document to 'document.txt'");

    TextEditor ed2;
    initEditor(&ed2);
    TEST_ASSERT(loadDocument(&ed2, "document.txt"), "Load document from 'document.txt'");
    TEST_ASSERT(strcmp(ed2.document, "Hello, Persistent World!") == 0, "Loaded content matches saved content");
    TEST_ASSERT(isEmpty(&ed2.undoStack) && isEmpty(&ed2.redoStack), "Loaded document has empty undo/redo stacks");

    /* Edge Case 28: File not found */
    TEST_ASSERT(!loadDocument(&ed2, "non_existent_file_98765.txt"), "Loading non-existent file should fail gracefully");

    freeEditor(&ed);
    freeEditor(&ed2);
}

/* ========================================================================= */
/* 4. RELIABILITY AND NEW FEATURES TESTS                                     */
/* ========================================================================= */
static void testReliabilityAndNewFeatures(void) {
    printf("\n--- Running Reliability & New Features Tests ---\n");
    TextEditor ed;
    initEditor(&ed);

    /* Test 1: Deletion safe bounds checking against integer overflow */
    insertText(&ed, 0, "Testing Overflow");
    TEST_ASSERT(!deleteText(&ed, SIZE_MAX, 1), "Delete with pos = SIZE_MAX should safely fail without overflow");
    TEST_ASSERT(!deleteText(&ed, 2, SIZE_MAX), "Delete with count = SIZE_MAX should safely fail without overflow");
    TEST_ASSERT(!applyDelete(&ed, SIZE_MAX, 1, NULL), "applyDelete with pos = SIZE_MAX safely fails");
    TEST_ASSERT(!applyDelete(&ed, 2, SIZE_MAX, NULL), "applyDelete with count = SIZE_MAX safely fails");

    /* Test 2: Word Count calculation */
    TEST_ASSERT(getWordCount("") == 0, "Word count of empty string is 0");
    TEST_ASSERT(getWordCount("   \t \n  ") == 0, "Word count of whitespace-only string is 0");
    TEST_ASSERT(getWordCount("SingleWord") == 1, "Word count of single word is 1");
    TEST_ASSERT(getWordCount("  Hello   World  From  C11  ") == 4, "Word count of spaced text is 4");
    TEST_ASSERT(getWordCount(ed.document) == 2, "Word count of 'Testing Overflow' is 2");

    /* Test 3: Document Status Lifecycle */
    TextEditor edStatus;
    initEditor(&edStatus);
    TEST_ASSERT(edStatus.status == DOC_NEW, "Initial editor status is DOC_NEW");
    TEST_ASSERT(strcmp(getDocumentStatusStr(edStatus.status), "New") == 0, "Status string is 'New'");

    insertText(&edStatus, 0, "Sample");
    TEST_ASSERT(edStatus.status == DOC_MODIFIED, "Status after insertText is DOC_MODIFIED");
    TEST_ASSERT(strcmp(getDocumentStatusStr(edStatus.status), "Modified") == 0, "Status string is 'Modified'");

    saveDocument(&edStatus, "document.txt");
    TEST_ASSERT(edStatus.status == DOC_SAVED, "Status after saveDocument is DOC_SAVED");
    TEST_ASSERT(strcmp(getDocumentStatusStr(edStatus.status), "Saved") == 0, "Status string is 'Saved'");

    deleteText(&edStatus, 0, 1);
    TEST_ASSERT(edStatus.status == DOC_MODIFIED, "Status after deleteText is DOC_MODIFIED");

    undo(&edStatus);
    TEST_ASSERT(edStatus.status == DOC_MODIFIED, "Status after undo is DOC_MODIFIED");

    redo(&edStatus);
    TEST_ASSERT(edStatus.status == DOC_MODIFIED, "Status after redo is DOC_MODIFIED");

    loadDocument(&edStatus, "document.txt");
    TEST_ASSERT(edStatus.status == DOC_SAVED, "Status after loadDocument is DOC_SAVED");

    /* Test 4: pushAdopt ownership transfer */
    Stack stackAdopt;
    initializeStack(&stackAdopt);
    char *heapStr = (char *)malloc(32);
    strcpy(heapStr, "Adopted String");
    TEST_ASSERT(pushAdopt(&stackAdopt, OP_INSERT, heapStr, 42), "pushAdopt successfully takes ownership");
    TEST_ASSERT(stackAdopt.size == 1, "Stack size is 1 after pushAdopt");
    TEST_ASSERT(strcmp(stackAdopt.top->text, "Adopted String") == 0, "Adopted text content matches");

    OperationType poppedType;
    char *poppedText = NULL;
    size_t poppedPos = 0;
    TEST_ASSERT(pop(&stackAdopt, &poppedType, &poppedText, &poppedPos), "Pop adopted string succeeds");
    TEST_ASSERT(poppedText == heapStr, "Popped text pointer is the exact adopted heap pointer");
    free(poppedText);
    clearStack(&stackAdopt);

    freeEditor(&ed);
    freeEditor(&edStatus);
}

int main(void) {
    printf("====================================================\n");
    printf("        RUNNING DSA TEXT EDITOR TEST SUITE          \n");
    printf("====================================================\n");

    testStackOperations();
    testRequiredScenario();
    testEdgeCases();
    testReliabilityAndNewFeatures();

    printf("\n====================================================\n");
    printf("TEST SUMMARY: %d / %d Tests Passed (%.1f%%)\n",
           passedTests, totalTests, (100.0 * passedTests) / totalTests);
    printf("====================================================\n");

    return (totalTests == passedTests) ? 0 : 1;
}
