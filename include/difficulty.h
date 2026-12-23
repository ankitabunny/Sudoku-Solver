#ifndef DIFFICULTY_H
#define DIFFICULTY_H

#include <stdbool.h>
#include <stdint.h>

#include "sudoku.h"
#include "solver.h"

// ======================================================================
//                      Difficulty Levels
// ======================================================================

/*  Represents the estimated difficulty of a Sudoku puzzle.

    Difficulty is determined using logical techniques
    and the amount of guessing required.

    Levels:
        EASY     - Basic solving techniques
        MEDIUM   - Intermediate solving techniques
        HARD     - Advanced logical techniques
        EXPERT   - Complex techniques or significant guessing

        INVALID  - Puzzle does not have exactly one solution.
*/
typedef enum {
    DIFF_EASY=0,
    DIFF_MEDIUM, DIFF_HARD, DIFF_EXPERT,
    DIFF_INVALID
} Difficulty;

// ======================================================================
//                      Difficulty Report
// ======================================================================

/*  Stores the result of Sudoku difficulty evaluation.

    Members:
        level   - Classified difficulty level
        score   - Numerical difficulty score. Higher score indicates greater difficulty.
        clues   - Number of initially filled cells.
        hardest - Most advanced solving technique required during logical solving.

        guesses - Number of branching operations required beyond logical solving.

    Note:
        A puzzle without exactly one solution receives DIFF_INVALID.
*/
typedef struct {
    Difficulty level;
    int score,clues;
    SolverTechnique hardest;
    uint64_t guesses;
} DifficultyReport;


// ======================================================================
//                      Difficulty Evaluation
// ======================================================================

/*  Evaluate the difficulty of a Sudoku puzzle.

    Parameters:
        logic  - Solver implementing logical techniques
        puzzle - Sudoku puzzle to evaluate
        out    - Receives difficulty report

    Behaviour:
        - Executes logical solving with step tracing.
        - Tracks the hardest technique required.
        - Performs a unique-solution check.
        - Calculates a difficulty score.
        - Assigns a difficulty category.

    Returns:
        true  - Evaluation completed. DIFF_INVALID is possible if the puzzle has zero or multiple solutions.
        false - Invalid arguments or memory allocation failure.

    Important:
        The original puzzle must not be modified.
*/
bool difficulty_rate(const Solver *logic, const Sudoku *puzzle, DifficultyReport *out);

// ======================================================================
//                      Difficulty Name
// ======================================================================

/*  Convert difficulty level into a readable string.

    Parameters:
        d - Difficulty enumeration value
*/
const char *difficulty_name(Difficulty d);

#endif
