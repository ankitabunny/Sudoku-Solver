#ifndef SOLVER_H
#define SOLVER_H

#include <stdbool.h>
#include <stdint.h>
#include "sudoku.h"


// ======================================================================
//                      Solver Status Codes
// ======================================================================

//  Describes the result of a Sudoku solving operation.
typedef enum {
    SOLVER_SOLVED = 0,   // Requested solution search completed
    SOLVER_UNSOLVABLE,   // No solution exists
    SOLVER_MULTIPLE,     // At least two solutions found
    SOLVER_LIMIT,        // Node limit reached; result unknown
    SOLVER_ABORTED,      // Step callback requested termination
    SOLVER_ERR_ARG,      // Invalid arguments
    SOLVER_ERR_NOMEM,    // Memory allocation failed
    SOLVER_ERR_INTERNAL  // Internal solver error
} SolverStatus;

/*  Solution-count contract:

    max_solutions = 1:
        SOLVER_SOLVED means at least one solution found.

    max_solutions = 2:
        SOLVER_SOLVED means exactly one solution found.
        SOLVER_MULTIPLE means at least two solutions found.

    Search stops once the requested number of solutions is found.
*/


// ======================================================================
//                      Solving Techniques
// ======================================================================

//  Identifies the technique responsible for a solving operation.
typedef enum {
    TECH_GUESS = 0,       // Branching or trial and error
    TECH_NAKED_SINGLE,    // Cell has exactly one candidate
    TECH_HIDDEN_SINGLE,   // Value has only one possible position
    TECH_NAKED_PAIR,      // Two cells share the same two candidates
    TECH_NAKED_TRIPLE,    // Three cells share three candidates
    TECH_FORWARD_CHECK,   // Check candidates after a placement
    TECH_DLX_ROW          // Exact-cover row selected by DLX
} SolverTechnique;


// ======================================================================
//                      Solver Step Information
// ======================================================================

//  Defines the type of operation performed by the solver.
typedef enum {
    STEP_PLACE,       // Place a value in a cell
    STEP_ELIMINATE,   // Eliminate a candidate value
    STEP_BACKTRACK    // Undo a previous decision
} SolverStepType;


/*  Contains information about one solver operation.

    Members:
        type  - Type of operation
        tech  - Technique responsible for operation
        row   - Affected row
        col   - Affected column
        value - Placed or eliminated value (1 to n)
        depth - Current search depth

    Coordinates use zero-based indexing.
*/
typedef struct {
    SolverStepType type;
    SolverTechnique tech;

    int row;
    int col;

    int value;
    int depth;
} SolverStep;


// ======================================================================
//                      Step Callback
// ======================================================================

/*  Callback function used to observe solver execution.

    Parameters:
        step - Information about current solving operation
        user - User-defined context pointer

    Returns:
        true  - Continue solving
        false - Abort solving
*/
typedef bool (*SolverStepFn)(const SolverStep *step, void *user);


// ======================================================================
//                      Solver Configuration
// ======================================================================

/*  Controls the behaviour of a solving algorithm.

    Members:
        max_solutions - Maximum solutions to search for, Must be >= 1.

        node_limit    - Maximum recursive calls, 0 means unlimited.

        on_step       - Optional callback for solver operations, NULL disables tracing.

        user          - Custom data passed to callback.

    Default configuration is provided by solver_options_default().
*/
typedef struct {
    int max_solutions;
    uint64_t node_limit;

    SolverStepFn on_step;
    void *user;
} SolverOptions;


// ======================================================================
//                      Solver Statistics
// ======================================================================

/*
    Stores performance metrics collected during solving.

    Members:
        recursive_calls - Number of recursive calls
        backtracks      - Number of backtracking operations
        placements      - Number of value placements
        eliminations    - Number of candidate eliminations
        max_depth       - Maximum search depth reached
        time_ns         - Total execution time in nanoseconds

    Note:
        time_ns is calculated by solver_run().
        Individual algorithms must not modify it.
*/
typedef struct {
    uint64_t recursive_calls;
    uint64_t backtracks;
    uint64_t placements;
    uint64_t eliminations;

    int max_depth;

    uint64_t time_ns;
} SolverStats;


// ======================================================================
//                      Solver Result
// ======================================================================

/*  Stores the result of a solving operation.

    Members:
        solution - First discovered solution. NULL if no solution was found.

        solutions_found - Number of solutions discovered.

        stats - Performance statistics.

    Memory:
        Caller owns the solution.
        Release using solver_result_free().
*/
typedef struct {
    Sudoku *solution;
    int solutions_found;
    SolverStats stats;
} SolverResult;


// ======================================================================
//                      Solver Algorithm Interface
// ======================================================================

/*  Common interface for all Sudoku solving algorithms.

    Members:
        name        - Unique algorithm name.
        description - Short algorithm description.
        solve       - Algorithm implementation.

    Parameters passed to solve:
        work - Private working copy of the puzzle.
        opt  - Solver configuration.
        res  - Receives solution and performance statistics.

    Rules:
        - Modify work freely.
        - Do not modify the original puzzle.
        - Store the first solution using sudoku_clone().
        - Populate solutions_found and all statistics except time_ns.
        - Do not print output, use global variables.
*/
typedef struct {
    const char *name;
    const char *description;

    SolverStatus (*solve)(
        Sudoku *work,
        const SolverOptions *opt,
        SolverResult *res
    );
} Solver;


// ======================================================================
//                      Solver Framework API
// ======================================================================

/*  Create default solver configuration.

    Returns:    Default SolverOptions structure.
*/
SolverOptions solver_options_default(void);


/*  Execute a selected solving algorithm.

    Parameters:
        alg    - Selected solver algorithm
        puzzle - Original Sudoku puzzle
        opt    - Optional solver configuration (NULL = defaults)
        res    - Receives solving result

    Behaviour:
        - Initializes result structure.
        - Creates a private puzzle copy.
        - Executes the selected algorithm.
        - Measures execution time.
        - Preserves the original puzzle.

    Returns:
        SolverStatus indicating solving result.

    Important:
        This is the recommended entry point for all algorithms.
*/
SolverStatus solver_run(
    const Solver *alg,
    const Sudoku *puzzle,
    const SolverOptions *opt,
    SolverResult *res
);


/*  Release resources associated with a solver result.

    Parameters:
        res - Solver result to release

    Behaviour:
        Frees the stored solution and resets result data.
*/
void solver_result_free(SolverResult *res);


// ======================================================================
//                      Solver Registry
// ======================================================================

/*  Find a solver using its registered name.

    Parameters:
        name - Algorithm name

    Returns:
        Pointer to matching solver.
        NULL if algorithm is unknown.
*/
const Solver *solver_find(const char *name);


/*  Retrieve solver by registry index.

    Parameters:
        index - Zero-based solver index

    Returns:
        Pointer to solver.
        NULL if index is invalid.
*/
const Solver *solver_at(int index);


/*  Get number of registered solving algorithms.

    Returns:
        Total number of available solvers.
*/
int solver_count(void);


// ======================================================================
//                      Error Messages
// ======================================================================

/*  Convert solver status into a readable message.

    Parameters:
        st - Solver status code

    Returns:
        Constant string describing the status.
*/
const char *solver_status_str(SolverStatus st);


#endif
