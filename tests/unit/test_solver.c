
#include <stdio.h>
#include <string.h>
#include "solver.h"
#include "validator.h"

static int checks = 0, fails = 0;
#define CHECK(cond) do { checks++; if (!(cond)) { fails++; \
    printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)

static const char *EASY =
    "53..7....6..195....98....6.8...6...34..8.3..17...2...6.6....28....419..5....8..79";
static const char *SOLVED =
    "534678912672195348198342567859761423426853791713924856961537284287419635345286179";
/* Valid on paper (no duplicates) but cell (0,8) has no candidate. */
static const char *UNSOLVABLE =
    "12345678.........9..............................................................";

static Sudoku *load(const char *s) {
    Sudoku *p = NULL; ValidationReport r;
    validator_parse_string(s, 9, &p, &r);
    return p;
}

static void test_solver(const Solver *alg) {
    printf("-- testing %s\n", alg->name);
    SolverOptions o = solver_options_default();
    SolverResult res;

    /* 1. Easy puzzle: correct answer, input untouched, stats counted. */
    Sudoku *p = load(EASY), *want = load(SOLVED);
    int before = p->filled;
    CHECK(solver_run(alg, p, &o, &res) == SOLVER_SOLVED);
    CHECK(res.solution && memcmp(res.solution->cells, want->cells, 81) == 0);
    CHECK(p->filled == before);
    CHECK(res.stats.recursive_calls > 0 || res.stats.placements > 0);
    solver_result_free(&res);
    sudoku_destroy(p); sudoku_destroy(want);

    /* 2. Unsolvable. */
    p = load(UNSOLVABLE);
    CHECK(p != NULL);
    CHECK(solver_run(alg, p, &o, &res) == SOLVER_UNSOLVABLE);
    CHECK(res.solution == NULL && res.solutions_found == 0);
    solver_result_free(&res);
    sudoku_destroy(p);

    /* 3. Empty grid has many solutions: must report MULTIPLE at limit 2. */
    p = sudoku_create(9);
    o.max_solutions = 2;
    CHECK(solver_run(alg, p, &o, &res) == SOLVER_MULTIPLE);
    CHECK(res.solutions_found == 2);
    solver_result_free(&res);
    sudoku_destroy(p);

    /* 4. Already solved input. */
    o.max_solutions = 1;
    p = load(SOLVED);
    CHECK(solver_run(alg, p, &o, &res) == SOLVER_SOLVED);
    solver_result_free(&res);
    sudoku_destroy(p);

    /* 5. Bad arguments. */
    CHECK(solver_run(alg, NULL, &o, &res) == SOLVER_ERR_ARG);
}

int main(void) {
    if (solver_count() == 0) printf("no solvers registered yet\n");
    for (int i = 0; i < solver_count(); i++) test_solver(solver_at(i));
    printf("%d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
