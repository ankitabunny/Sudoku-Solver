
#ifndef SOLVER_H
#define SOLVER_H

#include <stdbool.h>
#include <stdint.h>
#include "sudoku.h"

typedef enum {
    SOLVER_SOLVED = 0,   /* found all solutions asked for (see max_solutions) */
    SOLVER_UNSOLVABLE,   /* search space exhausted, zero solutions            */
    SOLVER_MULTIPLE,     /* >= 2 solutions (only when max_solutions >= 2)     */
    SOLVER_LIMIT,        /* node_limit reached, result unknown                */
    SOLVER_ABORTED,      /* step callback returned false                      */
    SOLVER_ERR_ARG,
    SOLVER_ERR_NOMEM,
    SOLVER_ERR_INTERNAL  /* solver returned an invalid grid: a bug            */
} SolverStatus;

/* Contract for max_solutions = 2: SOLVED means exactly one solution,
 * MULTIPLE means at least two. max_solutions = 1 stops at the first. */

typedef enum {
    TECH_GUESS = 0,      /* branching / trial and error */
    TECH_NAKED_SINGLE,
    TECH_HIDDEN_SINGLE,
    TECH_NAKED_PAIR,
    TECH_NAKED_TRIPLE,
    TECH_FORWARD_CHECK,
    TECH_DLX_ROW
} SolverTechnique;

typedef enum { STEP_PLACE, STEP_ELIMINATE, STEP_BACKTRACK } SolverStepType;

typedef struct {
    SolverStepType  type;
    SolverTechnique tech;
    int row, col;        /* cell affected                          */
    int value;           /* placed or eliminated value (1..n)      */
    int depth;           /* current search depth                   */
} SolverStep;

/* Return false to abort the solve (status SOLVER_ABORTED). */
typedef bool (*SolverStepFn)(const SolverStep *step, void *user);

typedef struct {
    int          max_solutions;  /* >= 1, default 1                 */
    uint64_t     node_limit;     /* max recursive calls, 0 = none   */
    SolverStepFn on_step;        /* NULL = no tracing (fast path)   */
    void        *user;           /* passed through to on_step       */
} SolverOptions;

typedef struct {
    uint64_t recursive_calls;
    uint64_t backtracks;
    uint64_t placements;
    uint64_t eliminations;
    int      max_depth;
    uint64_t time_ns;            /* filled by solver_run, not by algorithms */
} SolverStats;

typedef struct {
    Sudoku     *solution;        /* first solution, or NULL. Caller owns it. */
    int         solutions_found;
    SolverStats stats;
} SolverResult;

/* An algorithm. `work` is a private scratch copy: modify it freely, leave it
 * in any state. Fill res->solution (via sudoku_clone), solutions_found and
 * every stats field except time_ns. Never print, never use globals. */
typedef struct {
    const char *name;            /* "backtracking", "mrv", "dlx", ...  */
    const char *description;
    SolverStatus (*solve)(Sudoku *work, const SolverOptions *opt,
                          SolverResult *res);
} Solver;

/* ---- Framework API (implemented in solver.c) ---- */
SolverOptions solver_options_default(void);

/* The only way callers should run an algorithm. Never modifies `puzzle`.
 * opt may be NULL for defaults. res is always initialised. */
SolverStatus solver_run(const Solver *alg, const Sudoku *puzzle,
                        const SolverOptions *opt, SolverResult *res);
void solver_result_free(SolverResult *res);

/* Registry, so UI and benchmarks can list and select algorithms. */
const Solver *solver_find(const char *name);   /* NULL if unknown */
const Solver *solver_at(int index);            /* NULL past the end */
int           solver_count(void);

const char *solver_status_str(SolverStatus st);

#endif
