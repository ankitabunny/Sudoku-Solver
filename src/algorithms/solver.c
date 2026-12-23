
#include "solver.h"
#include "validator.h"

#include <string.h>     // memset(), strcmp()
#include <time.h>       // timespec_get(), struct timespec


// ======================================================================
//                      Solver Registry
// ======================================================================

/*  Registry containing all available Sudoku algorithms.

    Each algorithm is implemented in a separate module.

    Integration:
        - Each member declares its Solver object in their header.
        - Add its address to this registry when integrated.

    Currently planned:
        - Backtracking
        - MRV
        - Dancing Links (DLX)

    NULL marks the end of the registry.
*/
static const Solver *const REGISTRY[] = {
    /* &SOLVER_BACKTRACKING, */
    /* &SOLVER_MRV,          */
    /* &SOLVER_DLX,          */
    NULL
};


// ======================================================================
//                      Default Solver Options
// ======================================================================

/*  Initialize default solver configuration.

    Returns:
        SolverOptions structure with default settings.

    Default values:
        max_solutions = 1
        node_limit    = 0 (unlimited)
        on_step       = NULL
        user          = NULL

    memset() initializes all optional fields to zero.
*/
SolverOptions solver_options_default(void) {
    SolverOptions o;
    memset(&o, 0, sizeof o);
    o.max_solutions = 1;
    return o;
}


// ======================================================================
//                      Result Memory Management
// ======================================================================

/*  Release memory associated with solver result.

    Parameters:
        res - Solver result to destroy

    Behaviour:
        - Destroys stored solution.
        - Sets solution pointer to NULL.

    Passing NULL is safe.
*/
void solver_result_free(SolverResult *res) {
    if (!res)   return;
    sudoku_destroy(res->solution);
    res->solution = NULL;
}


// ======================================================================
//                      Execution Time Calculation
// ======================================================================

/*
    Calculate elapsed execution time in nanoseconds.

    Parameters:
        a - Starting timestamp
        b - Ending timestamp

    Returns:
        Elapsed time in nanoseconds.

    Note:
        Uses seconds and nanoseconds from struct timespec.
*/
static uint64_t elapsed_ns(const struct timespec *a, const struct timespec *b) {
    return (uint64_t)(b->tv_sec - a->tv_sec) * 1000000000ull + (uint64_t)(b->tv_nsec - a->tv_nsec);
}


// ======================================================================
//                      Main Solver Execution
// ======================================================================

/*  Execute a selected Sudoku solving algorithm.

    Parameters:
        alg    - Selected solving algorithm
        puzzle - Original Sudoku puzzle
        opt    - Solver configuration (NULL = defaults)
        res    - Receives solving result

    Behaviour:
        1. Validate function arguments.
        2. Initialize result structure.
        3. Load default options if required.
        4. Create independent working copy.
        5. Measure algorithm execution time.
        6. Execute selected algorithm.
        7. Destroy working copy.
        8. Verify returned solution independently.

    Important:
        - Original puzzle is never modified.
        - Algorithms work only on private copies.
        - Invalid algorithm solutions are rejected.

    Returns:
        SolverStatus describing execution result.
*/
SolverStatus solver_run(const Solver *alg, const Sudoku *puzzle,const SolverOptions *opt,SolverResult *res) {
    // Result pointer is mandatory.
    if (!res)
        return SOLVER_ERR_ARG;

    // Initialize result to a safe empty state.
    memset(res, 0, sizeof *res);

    // Validate algorithm and puzzle pointers.
    if (!alg || !alg->solve || !puzzle)
        return SOLVER_ERR_ARG;

    // Use provided options or default configuration.
    SolverOptions o = opt ? *opt : solver_options_default();

    // Ensure at least one solution is requested.
    if (o.max_solutions < 1)
        o.max_solutions = 1;

    // Create private working copy.
    Sudoku *work = sudoku_clone(puzzle);

    if (!work)
        return SOLVER_ERR_NOMEM;

    // Record starting timestamp.
    struct timespec t0, t1;

    timespec_get(&t0, TIME_UTC);

    // Execute selected solving algorithm.
    SolverStatus st = alg->solve(work, &o, res);

    // Record ending timestamp.
    timespec_get(&t1, TIME_UTC);

    // Store algorithm execution duration.
    res->stats.time_ns = elapsed_ns(&t0, &t1);

    // Release working board.
    sudoku_destroy(work);

    /*  Defensive solution verification.

        Never trust an algorithm's returned solution.

        A successful solver must return:
            - A non-NULL solution.
            - A completely filled board.
            - A conflict-free Sudoku solution.

        Invalid results indicate an internal solver error.
    */
    if (st == SOLVER_SOLVED || st == SOLVER_MULTIPLE) {
        if (!res->solution ||
            !validator_is_solved(res->solution)) {
            solver_result_free(res);

            return SOLVER_ERR_INTERNAL;
        }
    }

    return st;
}


// ======================================================================
//                      Solver Registry Functions
// ======================================================================

/*  Get the number of registered algorithms.

    Returns:
        Number of available solvers.

    Registry traversal stops at NULL.
*/
int solver_count(void) {
    int n = 0;
    while (REGISTRY[n]) n++;

    return n;
}


/*  Retrieve solver using registry index.

    Parameters:
        i - Zero-based registry index

    Returns:
        Pointer to registered solver.
        NULL if index is invalid.
*/
const Solver *solver_at(int i) {
    return (i >= 0 && i < solver_count()) ? REGISTRY[i]: NULL;
}


/*  Find a solver using its registered name.

    Parameters:
        name - Algorithm name

    Returns:
        Matching solver pointer.
        NULL if name is NULL or unknown.
*/
const Solver *solver_find(const char *name) {
    if (!name)  return NULL;

    for (int i = 0; REGISTRY[i]; i++) {
        if (strcmp(REGISTRY[i]->name, name) == 0)
            return REGISTRY[i];
    }

    return NULL;
}


// ======================================================================
//                      Solver Error Messages
// ======================================================================

/*  Convert solver status into a readable message.

    Parameters:
        st - Solver status code

    Returns:
        Constant string describing the status.
*/
const char *solver_status_str(SolverStatus st) {
    static const char *const msg[] = {
        "Solved",
        "Unsolvable",
        "Multiple Solutions",
        "Limit Reached",
        "Aborted",
        "Bad Argument",
        "Out of Memory",
        "Internal Error"
    };

    return (st >= 0 && st <= SOLVER_ERR_INTERNAL)? msg[st]  : "Unknown";
}
