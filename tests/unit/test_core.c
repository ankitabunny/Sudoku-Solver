#include <stdio.h>
#include <string.h>
#include "sudoku.h"
#include "validator.h"

static int checks = 0, fails = 0;
#define CHECK(cond) do { checks++; if (!(cond)) { fails++; \
    printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)

static const char *SOLVED =
    "534678912672195348198342567859761423426853791713924856961537284287419635345286179";

static void test_lifecycle(void) {
    CHECK(sudoku_create(0) == NULL);
    CHECK(sudoku_create(5) == NULL);
    sudoku_destroy(NULL);                       /* must not crash */
    Sudoku *s = sudoku_create(9);
    CHECK(s && s->n == 9 && s->box == 3 && s->filled == 0);
    sudoku_destroy(s);
}

static void test_set_clear(void) {
    Sudoku *s = sudoku_create(9);
    CHECK(sudoku_set(s, 0, 0, 5) == SUDOKU_OK);
    CHECK(sudoku_get(s, 0, 0) == 5 && s->filled == 1);
    CHECK(sudoku_set(s, 0, 0, 3) == SUDOKU_ERR_OCCUPIED);
    CHECK(sudoku_set(s, 0, 8, 5) == SUDOKU_ERR_CONFLICT);   /* row */
    CHECK(sudoku_set(s, 8, 0, 5) == SUDOKU_ERR_CONFLICT);   /* column */
    CHECK(sudoku_set(s, 1, 1, 5) == SUDOKU_ERR_CONFLICT);   /* box */
    CHECK(sudoku_set(s, 0, 1, 10) == SUDOKU_ERR_RANGE);
    CHECK(sudoku_set(s, 0, 1, 0) == SUDOKU_ERR_RANGE);
    CHECK(sudoku_set(s, 9, 0, 1) == SUDOKU_ERR_RANGE);
    CHECK(sudoku_set(NULL, 0, 0, 1) == SUDOKU_ERR_NULL);
    CHECK(sudoku_get(s, 9, 9) == -1);
    CHECK(sudoku_clear(s, 0, 0) == SUDOKU_OK && s->filled == 0);
    CHECK(sudoku_set(s, 0, 8, 5) == SUDOKU_OK);             /* masks freed */
    sudoku_destroy(s);
}

static void test_candidates(void) {
    Sudoku *s = sudoku_create(9);
    CHECK(sudoku_candidates(s, 4, 4) == 0x1FFu);
    sudoku_set(s, 0, 0, 5);
    CHECK(((sudoku_candidates(s, 0, 1) >> 4) & 1u) == 0);   /* 5 gone */
    CHECK(((sudoku_candidates(s, 5, 5) >> 4) & 1u) == 1);   /* unrelated */
    CHECK(sudoku_candidates(s, 0, 0) == 0);                 /* filled */
    CHECK(sudoku_can_place(s, 0, 1, 4) && !sudoku_can_place(s, 0, 1, 5));
    sudoku_destroy(s);

    Sudoku *a = sudoku_create(4), *b = sudoku_create(16);
    CHECK(sudoku_candidates(a, 0, 0) == 0xFu);
    CHECK(sudoku_candidates(b, 0, 0) == 0xFFFFu);
    CHECK(sudoku_set(b, 15, 15, 16) == SUDOKU_OK);
    sudoku_destroy(a); sudoku_destroy(b);
}

static void test_clone(void) {
    Sudoku *s = sudoku_create(9);
    sudoku_set(s, 2, 2, 7);
    Sudoku *c = sudoku_clone(s);
    CHECK(c && sudoku_get(c, 2, 2) == 7 && c->filled == 1);
    sudoku_clear(c, 2, 2);
    CHECK(sudoku_get(s, 2, 2) == 7);                        /* independent */
    CHECK(sudoku_set(c, 2, 3, 7) == SUDOKU_OK);
    sudoku_destroy(s); sudoku_destroy(c);
}

static void test_validator(void) {
    Sudoku *s = NULL;
    ValidationReport rep;
    char buf[82];

    CHECK(validator_parse_string(SOLVED, 9, &s, &rep) == VALID_OK);
    CHECK(validator_is_solved(s));
    sudoku_clear(s, 4, 4);
    CHECK(!validator_is_solved(s));
    sudoku_destroy(s);

    memset(buf, '.', 81); buf[81] = 0;
    buf[0] = buf[1] = '5';                                  /* duplicate */
    CHECK(validator_parse_string(buf, 9, &s, &rep) == VALID_ERR_CONFLICT);
    CHECK(s == NULL && rep.count == 2 && rep.stored == 2);
    CHECK(rep.cells[0].row == 0 && rep.cells[0].col == 0);

    buf[1] = 'x';
    CHECK(validator_parse_string(buf, 9, &s, &rep) == VALID_ERR_FORMAT);
    CHECK(validator_parse_string("123", 9, &s, &rep) == VALID_ERR_FORMAT);
    CHECK(validator_parse_string(buf, 7, &s, &rep) == VALID_ERR_SIZE);
    CHECK(validator_parse_string(NULL, 9, &s, &rep) == VALID_ERR_NULL);

    uint8_t g[16] = {0};
    g[0] = 5;                                               /* > n=4 */
    CHECK(validator_check_grid(g, 4, &rep) == VALID_ERR_VALUE);
}

int main(void) {
    test_lifecycle();
    test_set_clear();
    test_candidates();
    test_clone();
    test_validator();
    printf("%d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
