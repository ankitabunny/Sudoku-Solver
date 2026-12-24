#ifndef CANDIDATE_H
#define CANDIDATE_H

#include <stddef.h>
#include <stdint.h>
#include "sudoku.h"

typedef enum {
    CAND_OK = 0,
    CAND_CONTRADICTION,  /* some cell has no candidates left */
    CAND_ERR_ARG,
    CAND_ERR_NOMEM
} CandStatus;

typedef struct { uint16_t cell; SudokuMask old; } CandTrailEntry;

typedef struct {
    uint8_t         n, box;
    SudokuMask     *mask;          /* n*n; one bit set = cell determined */
    CandTrailEntry *trail;         /* undo stack (private)               */
    size_t          trail_len, trail_cap;
    uint64_t        eliminations;  /* cumulative, NOT undone by rollback */
} Candidates;

/* Built from a board: filled cells get a single bit, empty cells get
 * sudoku_candidates(). Returns NULL on bad arg or no memory. */
Candidates *cand_create(const Sudoku *s);
Candidates *cand_clone(const Candidates *cd);   /* clone starts with empty trail */
void        cand_destroy(Candidates *cd);       /* NULL-safe */

static inline SudokuMask cand_get(const Candidates *cd, int r, int c) {
    return cd->mask[r * cd->n + c];
}
static inline int cand_count(SudokuMask m) {    /* popcount */
    int k = 0;
    while (m) { m &= m - 1; k++; }
    return k;
}
static inline int cand_single(SudokuMask m) {   /* value if exactly one bit, else 0 */
    if (!m || (m & (m - 1))) return 0;
    int v = 1;
    while (!(m & 1u)) { m >>= 1; v++; }
    return v;
}

bool cand_has_contradiction(const Candidates *cd);   /* any empty mask? */

/* Remove value v from one cell. No-op if already absent. */
CandStatus cand_eliminate(Candidates *cd, int r, int c, int v);

/* Fix cell to v and eliminate v from all peers (row, column, box).
 * Does NOT cascade into further singles: that is the solver's job. */
CandStatus cand_assign(Candidates *cd, int r, int c, int v);

/* Undo support: save a checkpoint, then roll back to restore all masks. */
size_t cand_checkpoint(const Candidates *cd);
void   cand_rollback(Candidates *cd, size_t checkpoint);

#endif
