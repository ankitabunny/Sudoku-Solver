
#include <stdio.h>      // printf()
#include <string.h>     // memset()
#include "sudoku.h"
#include "validator.h"


// ======================================================================
//                      Test Configuration
// ======================================================================

/*  Global test counters.

    checks - Total number of test cases executed
    fails  - Number of failed test cases
*/
static int checks = 0;
static int fails = 0;


/*
    CHECK macro:

    Parameters:
        cond - Condition to verify

    Behaviour:
        - Increments total check count.
        - If condition is false, increments failure count.
        - Prints file name, line number and failed condition.
*/
#define CHECK(cond) do { \
    checks++; \
    if (!(cond)) { \
        fails++; \
        printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); \
    } \
} while (0)


// ======================================================================
//                      Test Data
// ======================================================================

/*
    Known valid and completely solved 9x9 Sudoku puzzle.

    Used to test:
        - String parsing
        - Solution validation
        - Completed board verification
*/
static const char *SOLVED ="534678912672195348198342567859761423426853791713924856961537284287419635345286179";


// ======================================================================
//                      Board Lifecycle Tests
// ======================================================================

/*
    Test Sudoku board creation and destruction.

    Checks:
        - Unsupported dimensions are rejected.
        - Destroying NULL is safe.
        - Valid board is initialized correctly.
        - Initial filled count is zero.
*/
static void test_lifecycle(void) {

    CHECK(sudoku_create(0) == NULL);
    CHECK(sudoku_create(5) == NULL);

    // Destroying NULL must not crash.
    sudoku_destroy(NULL);

    // Create a valid 9x9 board.
    Sudoku *s = sudoku_create(9);

    CHECK(s && s->n == 9 &&
          s->box == 3 &&
          s->filled == 0);

    sudoku_destroy(s);
}


// ======================================================================
//                      Set and Clear Tests
// ======================================================================

/*  Test inserting and removing values.

    Checks:
        - Valid insertion.
        - Reading stored values.
        - Occupied cell detection.
        - Row, column and box conflicts.
        - Invalid values and coordinates.
        - NULL pointer handling.
        - Correct filled count updates.
        - Constraint masks update after clearing.
*/
static void test_set_clear(void) {

    Sudoku *s = sudoku_create(9);

    CHECK(sudoku_set(s,0,0,5) == SUDOKU_OK);

    CHECK(sudoku_get(s,0,0) == 5 &&   s->filled == 1);

    // Cannot insert into an occupied cell.
    CHECK(sudoku_set(s,0,0,3) == SUDOKU_ERR_OCCUPIED);

    // Duplicate in the same row.
    CHECK(sudoku_set(s,0,8,5) == SUDOKU_ERR_CONFLICT);

    // Duplicate in the same column.
    CHECK(sudoku_set(s,8,0,5) == SUDOKU_ERR_CONFLICT);

    // Duplicate in the same subgrid.
    CHECK(sudoku_set(s,1,1,5) == SUDOKU_ERR_CONFLICT);

    // Invalid values.
    CHECK(sudoku_set(s,0,1,10) == SUDOKU_ERR_RANGE);
    CHECK(sudoku_set(s,0,1,0) == SUDOKU_ERR_RANGE);

    // Invalid coordinates.
    CHECK(sudoku_set(s,9,0,1) == SUDOKU_ERR_RANGE);

    // NULL pointer handling.
    CHECK(sudoku_set(NULL,0,0,1) == SUDOKU_ERR_NULL);

    CHECK(sudoku_get(s,9,9) == -1);

    // Clear existing value.
    CHECK(sudoku_clear(s,0,0) == SUDOKU_OK &&   s->filled == 0);

    // Previously used constraint should now be available.
    CHECK(sudoku_set(s,0,8,5) == SUDOKU_OK);

    sudoku_destroy(s);
}


// ======================================================================
//                      Candidate Calculation Tests
// ======================================================================

/*  Test bitmask-based candidate calculation.

    Checks:
        - Empty board returns all possible candidates.
        - Used values are removed from candidates.
        - Unrelated cells retain valid candidates.
        - Filled cells return zero candidates.
        - sudoku_can_place() correctly identifies legal placements.
        - 4x4 and 16x16 candidate masks work correctly.
*/
static void test_candidates(void) {

    Sudoku *s = sudoku_create(9);

    CHECK(sudoku_candidates(s,4,4) == 0x1FFu);

    sudoku_set(s,0,0,5);

    // Value 5 must not be available in the same row.
    CHECK(((sudoku_candidates(s,0,1) >> 4) & 1u) == 0);

    // Value 5 remains available in an unrelated cell.
    CHECK(((sudoku_candidates(s,5,5) >> 4) & 1u) == 1);

    // Filled cell has no candidates.
    CHECK(sudoku_candidates(s,0,0) == 0);

    CHECK(sudoku_can_place(s,0,1,4));
    CHECK(!sudoku_can_place(s,0,1,5));

    sudoku_destroy(s);

    // Test other supported board dimensions.
    Sudoku *a = sudoku_create(4);
    Sudoku *b = sudoku_create(16);

    CHECK(sudoku_candidates(a,0,0) == 0xFu);
    CHECK(sudoku_candidates(b,0,0) == 0xFFFFu);

    CHECK(sudoku_set(b,15,15,16) == SUDOKU_OK);

    sudoku_destroy(a);
    sudoku_destroy(b);
}


// ======================================================================
//                      Board Cloning Tests
// ======================================================================

/*  Test independent board cloning.

    Checks:
        - Clone is successfully created.
        - Cell values are copied.
        - Filled count is copied.
        - Changes to clone do not affect original.
        - Clone can be independently modified.
*/
static void test_clone(void) {

    Sudoku *s = sudoku_create(9);

    sudoku_set(s,2,2,7);

    Sudoku *c = sudoku_clone(s);

    CHECK(c && sudoku_get(c, 2, 2) == 7 && c->filled == 1);

    // Clearing clone must not modify original.
    sudoku_clear(c,2,2);

    CHECK(sudoku_get(s,2,2) == 7);

    // Clone can accept an independent value.
    CHECK(sudoku_set(c,2,3,7) == SUDOKU_OK);

    sudoku_destroy(s);
    sudoku_destroy(c);
}


// ======================================================================
//                      Validator Tests
// ======================================================================

/*  Test Sudoku input validation and solution verification.

    Checks:
        - Valid solved puzzle parsing.
        - Complete solution verification.
        - Incomplete board detection.
        - Duplicate value detection.
        - Conflict position reporting.
        - Invalid characters.
        - Incorrect string length.
        - Unsupported board dimensions.
        - NULL input handling.
        - Cell values exceeding board dimension.
*/
static void test_validator(void) {

    Sudoku *s = NULL;
    ValidationReport rep;

    // Buffer for an 81-character 9x9 puzzle.
    char buf[82];

    // Parse a known valid solved Sudoku.
    CHECK(validator_parse_string(SOLVED, 9, &s, &rep) == VALID_OK);

    CHECK(validator_is_solved(s));

    // Removing a value makes the board incomplete.
    sudoku_clear(s,4,4);

    CHECK(!validator_is_solved(s));

    sudoku_destroy(s);

    // Initialize an empty Sudoku grid.
    memset(buf, '.', 81);
    buf[81] = '\0';

    // Introduce duplicate values in the first row.
    buf[0] = buf[1] = '5';

    CHECK(validator_parse_string(buf, 9, &s, &rep) == VALID_ERR_CONFLICT);

    CHECK(s == NULL &&rep.count == 2 && rep.stored == 2);

    // Verify first reported conflicting position.
    CHECK(rep.cells[0].row == 0 && rep.cells[0].col == 0);

    // Invalid character.
    buf[1] = 'x';

    CHECK(validator_parse_string(buf, 9, &s, &rep) == VALID_ERR_FORMAT);

    // Incorrect input length.
    CHECK(validator_parse_string("123", 9, &s, &rep) == VALID_ERR_FORMAT);

    // Unsupported board dimension.
    CHECK(validator_parse_string(buf, 7, &s, &rep) == VALID_ERR_SIZE);

    // NULL input.
    CHECK(validator_parse_string(NULL, 9, &s, &rep) == VALID_ERR_NULL);

    // Test value exceeding 4x4 board dimension.
    uint8_t g[16] = {0};

    g[0] = 5;

    CHECK(validator_check_grid(g, 4, &rep) == VALID_ERR_VALUE);
}


// ======================================================================
//                      Main Test Runner
// ======================================================================

/*  Execute all test groups.

    Returns:
        0 - All tests passed
        1 - One or more tests failed
*/
int main(void) {

    test_lifecycle();
    test_set_clear();
    test_candidates();
    test_clone();
    test_validator();

    // Display final test summary.
    printf("\n%d checks, %d failed\n", checks, fails);

    return fails ? 1 : 0;
}
