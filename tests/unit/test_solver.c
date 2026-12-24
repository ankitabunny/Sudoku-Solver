
#include <stdio.h>
#include <string.h>

#include "solver.h"
#include "validator.h"


// ======================================================================
//                      Test Configuration
// ======================================================================

/*  Global test counters.

    checks - Total number of test cases executed
    fails  - Number of failed test cases
*/
static int checks = 0;
static int fails = 0;


/*  CHECK macro:

    Parameters:
        cond - Condition to verify

    Behaviour:
        - Increments total check count.
        - Increments failure count if condition is false.
        - Prints failure location and failed condition.
*/
#define CHECK(cond) do { checks++; if (!(cond)) { fails++; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)


// ======================================================================
//                      Test Puzzle Data
// ======================================================================

//  Known easy Sudoku puzzle. Used to test basic solving and solution correctness.
static const char *EASY =   "53..7....6..195....98....6.8...6...34..8.3..17...2...6.6....28....419..5....8..79";

// Known completely solved Sudoku puzzle. Used as the expected solution for EASY.
static const char *SOLVED = "534678912672195348198342567859761423426853791713924856961537284287419635345286179";


//Valid-looking but unsolvable Sudoku puzzle. Used to test zero-solution detection.
static const char *UNSOLVABLE = "12345678.........9..............................................................";


// ======================================================================
//                      Helper Function
// ======================================================================

/*  Convert a text-based Sudoku puzzle into a Sudoku board.

    Parameters:
        s - Puzzle string containing 81 characters

    Returns:
        Pointer to loaded Sudoku board.
        NULL if parsing or allocation fails.

    Memory:
        Caller owns the returned board.
        Release using sudoku_destroy().
*/
static Sudoku *load(const char *s) {
    Sudoku *p=NULL;
    ValidationReport r;

    validator_parse_string(s,9,&p,&r);

    return p;
}


// ======================================================================
//                      Solver Algorithm Tests
// ======================================================================

/*  Execute common test cases against a solver algorithm.

    Test cases:

        1. Easy puzzle:
           - Correct solution.
           - Original puzzle remains unchanged.
           - Solver statistics are recorded.

        2. Unsolvable puzzle:
           - Solver reports no solution.

        3. Multiple-solution puzzle:
           - Empty board has multiple solutions.
           - Solver detects at least two solutions.

        4. Already solved puzzle:
           - Solver accepts a completed valid board.

        5. Invalid arguments:
           - NULL puzzle is rejected.
*/
static void test_solver(const Solver *alg) {

    printf("-- testing %s\n", alg->name);

    SolverOptions o = solver_options_default();
    SolverResult res;


    // ------------------------------------------------------------------
    // Test 1: Easy puzzle
    // ------------------------------------------------------------------

    Sudoku *p = load(EASY);
    Sudoku *want = load(SOLVED);

    CHECK(p != NULL);
    CHECK(want != NULL);

    if (!p || !want) {
        sudoku_destroy(p);
        sudoku_destroy(want);
        return;
    }

    int before = p->filled;

    CHECK(solver_run(alg, p, &o, &res) == SOLVER_SOLVED);

    CHECK(res.solution != NULL);

    if (res.solution) {
        CHECK(memcmp(res.solution->cells, want->cells, 81) == 0);
    }

    CHECK(p->filled == before);

    CHECK(res.stats.recursive_calls > 0 || res.stats.placements > 0);

    solver_result_free(&res);
    sudoku_destroy(p);
    sudoku_destroy(want);


    // ------------------------------------------------------------------
    // Test 2: Unsolvable puzzle
    // ------------------------------------------------------------------

    p = load(UNSOLVABLE);

    CHECK(p != NULL);

    if (p) {
        CHECK(solver_run(alg, p, &o, &res) == SOLVER_UNSOLVABLE);

        CHECK(res.solution == NULL);
        CHECK(res.solutions_found == 0);

        solver_result_free(&res);
        sudoku_destroy(p);
    }


    // Test 3: Multiple-solution puzzle
    p = sudoku_create(9);
    CHECK(p != NULL);
    if (p) {
        o.max_solutions = 2;
        CHECK(solver_run(alg, p, &o, &res) == SOLVER_MULTIPLE);
        CHECK(res.solutions_found == 2);

        solver_result_free(&res);
        sudoku_destroy(p);
    }


    // Test 4: Already solved puzzle
    o.max_solutions = 1;
    p = load(SOLVED);
    CHECK(p != NULL);
    if (p) {
        CHECK(solver_run(alg, p, &o, &res) == SOLVER_SOLVED);

        solver_result_free(&res);
        sudoku_destroy(p);
    }


    // Test 5: Invalid arguments
    CHECK(solver_run(alg, NULL, &o, &res) == SOLVER_ERR_ARG);
}


// ======================================================================
//                      Main Test Runner
// ======================================================================

/*  Execute tests against every registered solver.

    Returns:
        0 - All tests passed
        1 - One or more tests failed
*/
int main(void) {

    if (solver_count() == 0) {
        printf("no solvers registered yet\n");
    }

    for (int i = 0; i < solver_count(); i++) {
        test_solver(solver_at(i));
    }

    printf("\n%d checks, %d failed\n", checks, fails);

    return fails ? 1 : 0;
}
