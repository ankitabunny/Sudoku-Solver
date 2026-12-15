#ifndef SUDOKU_H
#define SUDOKU_H

#include <stdbool.h>
#include <stdint.h>

typedef uint32_t SudokuMask;          /* bit (v-1) set => value v */

typedef enum {
    SUDOKU_OK = 0,
    SUDOKU_ERR_NULL,       /* NULL pointer argument            */
    SUDOKU_ERR_RANGE,      /* row/col/value out of range       */
    SUDOKU_ERR_OCCUPIED,   /* cell already filled; clear first */
    SUDOKU_ERR_CONFLICT    /* value already in row/col/box     */
} SudokuStatus;

/* Invariant: no row, column or box contains a duplicate value.
 * Fields are read-only for callers; mutate only via the API below. */
typedef struct {
    uint8_t     n;          /* side length: 4, 9 or 16        */
    uint8_t     box;        /* box side:    2, 3 or 4         */
    uint8_t    *cells;      /* n*n, 0 = empty, else 1..n      */
    SudokuMask *row_used;   /* n masks                        */
    SudokuMask *col_used;   /* n masks                        */
    SudokuMask *box_used;   /* n masks                        */
    int         filled;     /* number of non-empty cells      */
} Sudoku;

/* Lifecycle. create returns NULL on invalid n or allocation failure.
 * destroy(NULL) is safe. Caller owns every returned pointer. */
Sudoku *sudoku_create(int n);
Sudoku *sudoku_clone(const Sudoku *s);
void    sudoku_destroy(Sudoku *s);

/* Queries (no side effects). get returns -1 on bad args, 0 if empty. */
int        sudoku_get(const Sudoku *s, int r, int c);
int        sudoku_box_of(const Sudoku *s, int r, int c);
SudokuMask sudoku_candidates(const Sudoku *s, int r, int c); /* 0 if filled/bad */
bool       sudoku_can_place(const Sudoku *s, int r, int c, int v);
bool       sudoku_is_complete(const Sudoku *s);

/* Mutation. set validates everything; clear on an empty cell is a no-op. */
SudokuStatus sudoku_set(Sudoku *s, int r, int c, int v);
SudokuStatus sudoku_clear(Sudoku *s, int r, int c);

const char *sudoku_status_str(SudokuStatus st);

#endif
