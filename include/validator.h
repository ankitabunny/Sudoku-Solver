#ifndef VALIDATOR_H
#define VALIDATOR_H

#include "sudoku.h"

/* ----------------------------             Validator Configration          ----------------------------------
    Maximum number of confilicting cells strored 
    All conflicts are counted
*/
#define VALIDATOR_MAX_CONFLICTS 64

/*  ----------------------------             Validator Configration          ----------------------------------
    Describes state of validation operation
*/
typedef enum {
    VALID_OK = 0,           // Validation successful
    VALID_ERR_NULL,         // Required pointer is NULL
    VALID_ERR_SIZE,         // Unsupported board dimension
    VALID_ERR_FORMAT,       // Invalid input length or character
    VALID_ERR_VALUE,        // Cell value exceeds board dimension
    VALID_ERR_CONFLICT,     // Duplicate value detected
    VALID_ERR_NOMEM,        // Memory allocation failed
    VALID_ERR_INTERNAL      // Unexpected internal error
} ValidationStatus;

/*  ----------------------------             Conflict Information            ----------------------------------
    Represent position of conflicting cell

    Row, Column -> 0 to n-1
*/
typedef struct {
    int row,col;
} CellPos;


/*  ----------------------------             Validator Report            ----------------------------------
    Store validation result and conflict information

    Members:
        status - Result of validation
        count  - Total number of offending cells
        stored - Number of positions actually stored
        cells  - Stored conflicting cell positions

    If conflict exceed storage capacity , count still represent total number of offending cell
*/
typedef struct {
    ValidationStatus status;
    int count, stored;
    CellPos cells[VALIDATOR_MAX_CONFLICTS];
} ValidationReport;


/*  ----------------------------             Grid Validation           ----------------------------------
    Validate a Sudoku Grid

    Parameter :
        rep - Optional validation report (May be NULL)

    Checks:
        - Valid board represetation
        - Duplicate value in row, column, sub-grid
        - Legal Cell values

    Returns - ValidationStatus
*/
ValidationStatus validator_check_grid(
    const uint8_t *grid,
    int n,
    ValidationReport *rep
);

/* Validate a raw grid and construct a Sudoku board.

    Parameters:
        grid - Input grid containing n*n values
        n    - Board dimension (4, 9 or 16)
        out  - Receives the newly created Sudoku board
        rep  - Optional validation report

    Behaviour:
        - Validates the input grid first.
        - Creates a Sudoku board.
        - Loads values using the Sudoku board API.
        - Sets *out to NULL on failure.

    Memory:
        On success, caller owns the returned board.
        Release it using sudoku_destroy().

    Returns:    Validation Status
*/
ValidationStatus validator_load_grid(
    const uint8_t *grid,
    int n,
    Sudoku **out,
    ValidationReport *rep
);

/*  Parse a text-based Sudoku puzzle
    Behaviour:
        - Checks input length and characters.
        - Converts characters into numeric values.
        - Validates the resulting grid.
        - Creates a Sudoku board on success.
*/
ValidationStatus validator_parse_string(
    const char *str,
    int n,
    Sudoku **out,
    ValidationReport *rep
);

// Check whether Sudoku board is completely solved
bool validator_is_solved(const Sudoku *s);

// Error Messgae function
// Convert validation status into readable message
const char *validator_status_str(ValidationStatus s);
#endif
