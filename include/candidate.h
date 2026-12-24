#ifndef CANDIDATE_H
#define CANDIDATE_H

#include <stddef.h>
#include <stdint.h>
#include "sudoku.h"

// ======================================================================
//                      Candidate Status Codes
// ======================================================================

// Describe result of candidate operation
typedef enum {
    CAND_OK = 0,          // Operation completed successfully
    CAND_CONTRADICTION,   // A cell has no remaining candidates
    CAND_ERR_ARG,         // Invalid arguments
    CAND_ERR_NOMEM        // Memory allocation failed
} CandStatus;


// ======================================================================
//                      Candidate Trail Entry
// ======================================================================

/*  Stores the previous candidate mask of a modified cell.

    Members:
        cell - Linear index of the affected cell
        old  - Previous candidate mask

    Purpose:
        Used during rollback to restore candidate states.

    Index calculation:
        cell = row * n + column
*/
typedef struct {
    uint16_t cell;
    SudokuMask old;
} CandTrailEntry;


// ======================================================================
//                      Candidate Structure
// ======================================================================

/*  Maintains candidate information for every Sudoku cell.

    Members:
        n            - Board dimension (4, 9 or 16)
        box          - Subgrid dimension (2, 3 or 4)
        mask         - Candidate bitmask for each cell. One set bit represents a possible value.
        trail        - Stack containing previous candidate states. Used for undo operations.
        trail_len    - Number of currently stored trail entries.
        trail_cap    - Allocated capacity of the trail.

        eliminations - Cumulative number of candidate eliminations. Not decreased during rollback.

    Storage:
        mask contains n*n elements.
*/
typedef struct {
    uint8_t n,box;
    SudokuMask *mask;
    CandTrailEntry *trail;

    size_t trail_len,trail_cap;
    uint64_t elimations;
} Candidates;


// ======================================================================
//                      Candidate Lifecycle Functions
// ======================================================================

/*  Create candidate information from a Sudoku board.

    Parameters:
        s - Source Sudoku board

    Behaviour:
        - Allocates candidate storage.
        - Initializes masks for every cell.
        - Filled cells receive a single-bit mask.
        - Empty cells receive sudoku_candidates().

    Returns:
        Pointer to Candidates structure.
        NULL if arguments are invalid, memory allocation fails,
        or the source board is inconsistent.

    Memory:
        Release using cand_destroy().
*/
Candidates *cand_create(const Sudoku *s);

/*  Create an independent copy of candidate information.

    Parameters:
        cd - Source candidate structure

    Behaviour:
        - Copies all candidate masks.
        - Copies elimination statistics.
        - Creates independent trail storage.
        - Starts with an empty undo trail.

    Returns:
        Pointer to cloned Candidates structure.
        NULL if source is invalid or allocation fails.
*/
Candidates *cand_clone(const Candidates *cd);

/*  Destroy candidate information and release allocated memory.

    Parameters:
        cd - Candidate structure

    Behaviour:
        Frees candidate masks, trail storage and structure.

    Passing NULL is safe.
*/
void cand_destroy(Candidates *cd);


// ======================================================================
//                      Candidate Query Functions
// ======================================================================

//  Retrieve candidate mask of a cell.
static inline SudokuMask cand_get(const Candidates *cd,int r,int c) {
    return cd->mask[r*(cd->n)+c];
}

// COunt number of set-bits in candidate mask
static inline int cand_count(SudokuMask m) {
    int k=0;
    while (m) {
        m&=(m-1);
        k++;
    }

    return k;
}

/*  Retrieve the value represented by a single-bit mask.

    Parameters:
        m - Candidate bitmask

    Returns:
        1 to n - Value represented by the single set bit.
        0     - Mask contains zero or multiple set bits.
*/
static inline int cand_single(SudokuMask m) {
    if (!m || (m & (m-1))) return 0;

    int v=1;
    while (!(m & 1u)){
        m>>=1;
        v++;
    }

    return v;
}

/*  Check whether any cell has no remaining candidates.

    Parameters:
        cd - Candidate structure

    Returns:
        true  - At least one cell has an empty mask.
        false - All cells have at least one candidate.

    An empty candidate mask indicates a contradiction.
*/
bool cand_has_contradiction(const Candidates *cd);


// ======================================================================
//                      Candidate Modification
// ======================================================================

/*  Remove candidate value from specified cell

    Parameters
        cd - Candidate structure
        r,c -  Row and Column index
        v - Value to remove (1 to n)

    Return - Candidate Mask

    Behaviour
        - Remove the corresponding bit
        - Record previous mask in the trail
        - Do nothing if candidate is already absent
        - Update elimination statics
*/
CandStatus cand_eliminate(Candidates *cd,int r,int c,int v);

/*  Assign value to a particular cell

    Parameters
        cd      - Candidate structure
        r,c     - Row and Column index
        v       - Value to assign (1 to n) 

    Return - CandStatus


    Further constraint propogation is handled by solver module
*/
CandStatus cand_assign(Candidates *cd,int r,int c,int v);


// ======================================================================
//                      Undo and Rollback Functions
// ======================================================================

/*  Save the current candidate trail position.

    Parameters:
        cd - Candidate structure

    Returns:
        Current trail length.

    Purpose:
        Used as a checkpoint before making temporary candidate modifications.
*/
size_t cand_checkpoint(const Candidates *cd);

/*  Restore candidate masks to a previous checkpoint.

    Parameters:
        cd         - Candidate structure
        checkpoint - Previously saved trail position

    Behaviour:
        - Restores modified masks in reverse order.
        - Removes trail entries after checkpoint.
        - Preserves cumulative elimination statistics.

    Purpose:
        Supports backtracking and search exploration.

    Note:
        Checkpoint must not exceed the current trail length.
*/
void cand_rollback(Candidates *cd, size_t checkpoint);

#endif
