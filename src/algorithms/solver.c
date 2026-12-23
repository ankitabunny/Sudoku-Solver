#include "solver.h"
#include "validator.h"
#include <string.h>
#include <time.h>

/* Each member declares `extern const Solver SOLVER_X;` in their own header,
 * then adds one line below in their PR. */
static const Solver *const REGISTRY[] = {
    /* &SOLVER_BACKTRACKING, */
    /* &SOLVER_MRV,          */
    /* &SOLVER_DLX,          */
    NULL
};

SolverOptions solver_options_default(void) {
    SolverOptions o;
    memset(&o, 0, sizeof o);
    o.max_solutions = 1;
    return o;
}

void solver_result_free(SolverResult *res) {
    if (!res) return;
    sudoku_destroy(res->solution);
    res->solution = NULL;
}

static uint64_t elapsed_ns(const struct timespec *a, const struct timespec *b) {
    return (uint64_t)(b->tv_sec - a->tv_sec) * 1000000000ull
         + (uint64_t)(b->tv_nsec - a->tv_nsec);
}

SolverStatus solver_run(const Solver *alg, const Sudoku *puzzle,
                        const SolverOptions *opt, SolverResult *res) {
    if (!res) return SOLVER_ERR_ARG;
    memset(res, 0, sizeof *res);
    if (!alg || !alg->solve || !puzzle) return SOLVER_ERR_ARG;

    SolverOptions o = opt ? *opt : solver_options_default();
    if (o.max_solutions < 1) o.max_solutions = 1;

    Sudoku *work = sudoku_clone(puzzle);
    if (!work) return SOLVER_ERR_NOMEM;

    struct timespec t0, t1;
    timespec_get(&t0, TIME_UTC);
    SolverStatus st = alg->solve(work, &o, res);
    timespec_get(&t1, TIME_UTC);
    res->stats.time_ns = elapsed_ns(&t0, &t1);
    sudoku_destroy(work);

    /* Defensive check: never trust an algorithm's answer. */
    if (st == SOLVER_SOLVED || st == SOLVER_MULTIPLE) {
        if (!res->solution || !validator_is_solved(res->solution)) {
            solver_result_free(res);
            return SOLVER_ERR_INTERNAL;
        }
    }
    return st;
}

int solver_count(void) {
    int n = 0;
    while (REGISTRY[n]) n++;
    return n;
}

const Solver *solver_at(int i) {
    return (i >= 0 && i < solver_count()) ? REGISTRY[i] : NULL;
}

const Solver *solver_find(const char *name) {
    if (!name) return NULL;
    for (int i = 0; REGISTRY[i]; i++)
        if (strcmp(REGISTRY[i]->name, name) == 0) return REGISTRY[i];
    return NULL;
}

const char *solver_status_str(SolverStatus st) {
    static const char *const msg[] = {
        "solved", "unsolvable", "multiple solutions", "limit reached",
        "aborted", "bad argument", "out of memory", "internal error"
    };
    return (st >= 0 && st <= SOLVER_ERR_INTERNAL) ? msg[st] : "unknown";
}
