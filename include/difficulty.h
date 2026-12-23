
#ifndef DIFFICULTY_H
#define DIFFICULTY_H

#include <stdint.h>
#include "sudoku.h"
#include "solver.h"

typedef enum {
    DIFF_EASY = 0, DIFF_MEDIUM, DIFF_HARD, DIFF_EXPERT,
    DIFF_INVALID            /* no unique solution, so it can't be rated */
} Difficulty;

typedef struct {
    Difficulty      level;
    int             score;       /* finer-grained than level, higher = harder  */
    int             clues;
    SolverTechnique hardest;     /* hardest technique the logical pass needed  */
    uint64_t        guesses;     /* branches needed beyond pure logic          */
} DifficultyReport;

/* Rates by running `logic` with on_step tracing and a unique-solution check.
 * Returns false only on bad arguments or allocation failure; a puzzle with
 * zero or multiple solutions still returns true with level = DIFF_INVALID. */
bool difficulty_rate(const Solver *logic, const Sudoku *puzzle,
                     DifficultyReport *out);

const char *difficulty_name(Difficulty d);

#endif
