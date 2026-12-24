#ifndef GENERATOR_H
#define GENERATOR_H

#include <stdbool.h>
#include <stdint.h>

#include "sudoku.h"
#include "solver.h"
#include "difficulty.h"


// ======================================================================
//                      Generator Status Codes
// ======================================================================

//  Describes the result of a puzzle generation operation.
typedef enum {
    GEN_OK = 0,          // Puzzle generated successfully
    GEN_ERR_ARG,         // Invalid arguments or configuration
    GEN_ERR_NOMEM,       // Memory allocation failed
    GEN_ERR_ATTEMPTS     // Target difficulty not achieved within attempt limit
} GenStatus;


// ======================================================================
//                      Generator Configuration
// ======================================================================

/*  Controls Sudoku puzzle generation.

    Members:
        n - Board dimension (4, 9 or 16)
        target - Desired difficulty level
        seed - Random seed.Same seed and configuration should produce the same generated puzzle.
        min_clues - Minimum number of clues to retain 0 means automatically determined.
        max_attempts - Maximum generation retries. Default is 50.
        symmetric - If true, clues are removed in 180-degree rotationally symmetric pairs.

    Note:
        Configuration determines generation behaviour and reproducibility.
*/
typedef struct {
    int n;
    Difficulty target;
    uint32_t seed;
    int min_clues, max_attempts;
    bool symmetric;
} GeneratorConfig;

// ======================================================================
//                      Default Configuration
// ======================================================================

/*  Create default generator configuration.

    Parameters:
        n - Required board dimension (4, 9 or 16)

    Returns:
        Initialized GeneratorConfig.

    Default settings:
        - Target difficulty: implementation-defined default
        - Random seed: implementation-defined default
        - Minimum clues: automatic
        - Maximum attempts: 50
        - Symmetry: implementation-defined default
*/
GeneratorConfig generator_config_default(int n);

// ======================================================================
//                      Complete Solution Generation
// ======================================================================


/*  Generate a completely filled valid Sudoku board.

    Parameters:
        n    - Board dimension (4, 9 or 16)
        seed - Random seed for reproducible generation
        out  - Receives generated solution

    Behaviour:
        - Generates a complete Sudoku grid.
        - Ensures row, column and subgrid constraints.
        - Uses seed to control randomness.

    Returns:
        GEN_OK        - Solution generated successfully
        GEN_ERR_ARG   - Invalid dimension or output pointer
        GEN_ERR_NOMEM - Memory allocation failed

    Memory:
        Caller owns the returned board.
        Release using sudoku_destroy().
*/
GenStatus generator_make_solution(int n,uint32_t seed, Sudoku **out);

// ======================================================================
//                          Uniqueness Verification
// ======================================================================

/*  Check whether a Sudoku puzzle has exactly one solution.

    Parameters:
        checker - Solver used for solution counting
        puzzle  - Sudoku puzzle to verify

    Behaviour:
        - Requests at most two solutions.
        - Stops when two solutions are found.
        - A puzzle is unique only when exactly one solution exists.

    Returns:
        true  - Exactly one solution exists
        false - Zero or multiple solutions, or an error occurs
*/
bool generator_is_unique(const Solver *checker, const Sudoku *puzzle);


// ======================================================================
//                      Complete Puzzle Generation
// ======================================================================

/*  Generate a Sudoku puzzle with the requested difficulty.

    Parameters:
        cfg     - Generator configuration
        checker - Solver used for uniqueness verification
        logic   - Logical solver used for difficulty evaluation
        puzzle  - Receives generated puzzle
        solution - Receives its complete solution
        report  - Optional difficulty report

    Generation pipeline:
        1. Generate a complete valid Sudoku solution.
        2. Remove selected clues.
        3. Check that the puzzle retains a unique solution.
        4. Evaluate puzzle difficulty.
        5. Compare difficulty against target.
        6. Retry if target difficulty is not achieved.

    Returns:
        GenStatis

    Memory:
        On success:
            Caller owns puzzle and solution.
            Both must be released using sudoku_destroy().

        On failure:
            Both output pointers are NULL.

    Note:
        report may be NULL.
*/
GenStatus generator_make(
    const GeneratorConfig *cfg,
    const Solver *checker,
    const Solver *logic,
    Sudoku **puzzle,
    Sudoku **solution,
    DifficultyReport *report
);

#endif
