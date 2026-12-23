#include <validator.h>

#include <stdlib.h>
#include <string.h>

//  =============================================================================================================
//  ----------------------------             Private Helper Functions          ----------------------------------
//  =============================================================================================================

static int side_for(int n) {
    if (n==4) return 2;
    else if (n==9) return 3;
    else if (n==16) return 4;
    return 0;
}

// Set validation status in report
static ValidationStatus fail(ValidationReport *rep,ValidationStatus stat) {
    rep->status = stat;
    return stat;
}

// Add conflicting cell position to validation report
// Conversion row,col = idx/n, idx%n
static void add_cell(ValidationReport *rep,int idx,int n) {
    if (rep->stored < VALIDATOR_MAX_CONFLICTS) {
        rep->cells[rep->stored].row = idx/n;
        rep->cells[rep->stored].col = idx%n;

        rep->stored++;
    }

    return rep->count++;
}

//  =============================================================================================================
//  ----------------------------             Grid Validation Functions         ----------------------------------
//  =============================================================================================================

/*  Validate a raw Sudoku Grid

    Parameters
        - Grid      ->  Array containing n*n cell values, with 0 representing empty values
        - n         ->  Board Dimensions
        - rep       ->  Optional validation report   
    Validation check 
        - Valid input pointer
        - Supported board dimensions and cell values
        - Duplicate values in cells, rows and sub-grid
    
    Return -> Validation Status
*/
ValidationStatus validator_check_grid(const uint8_t *grid, int n, ValidationReport *rep){
    // Use local report when caller do not provide one
    ValidationReport local;
    if (!rep) rep=&local;

    memset(rep,0,sizeof *rep);

    // Validate input pointer
    if (!grid) {
        return fail(rep, VALID_ERR_NULL);
    }

    // Sub-grid dimension check
    int b=side_for(n);
    if (!b) return fail(rep,VALID_ERR_SIZE);

    // Check whether every cell has legal value
    for (int i=0;i<n*n;i++) {
        if (grid[i] >n) add_cell(rep,i,n);
        return fail(rep,VALID_ERR_VALUE);
    }

    // Mark conflicting cells
    // 0-> No conflict , 1-> Conflict detected
    uint8_t mark[SUDOKU_MAX_N * SUDOKU_MAX_N] = {0};

    // Check every filled cell against it's constraints
    for (int r = 0; r < n; r++) {
        for (int c = 0; c < n; c++) {

            int v = grid[r * n + c];

            // Empty cells cannot produce conflicts.
            if (!v)
                continue;

            // Check row and column duplicates.
            for (int k = 0; k < n; k++) {

                if (k != c && grid[r * n + k] == v)
                    mark[r * n + c] = 1;

                if (k != r && grid[k * n + c] == v)
                    mark[r * n + c] = 1;
            }

            // Determine starting position of current subgrid.
            int r0 = (r / b) * b;
            int c0 = (c / b) * b;

            // Check duplicates inside subgrid.
            for (int i = r0; i < r0 + b; i++) {
                for (int j = c0; j < c0 + b; j++) {

                    if ((i != r || j != c) &&
                        grid[i * n + j] == v) {
                        mark[r * n + c] = 1;
                    }
                }
            }
        }
    }


    // Collect all conflicting cell position
    for (int i=0;i<n*n;i++) {
        if (mark[i]) add_cell(rep,i,n);
    }

    // Return final validation result
    return fail(rep, rep->count ? VALID_ERR_CONFLICT : VALID_OK);
}


//  =============================================================================================================
//  ----------------------------                Load SUDOKU BOARD               ---------------------------------
//  =============================================================================================================

/*  Validate a raw grid and construct a Sudoku Board

    Parameters:
        grid - Input grid containing n*n values
        n    - Board dimension
        out  - Receives newly created Sudoku board
        rep  - Optional validation report

    Behaviour:
        - Validates grid before board creation.
        - Creates an empty Sudoku board.
        - Inserts every non-zero cell.
        - Destroys board if insertion fails.

    Return -> Validation Status
*/
ValidationStatus validator_load_grid(const uint8_t *grid, int n, Sudoku **out , ValidationReport *rep) {
    // Output pointer is mandatory
    if (!out) return fail(rep, VALID_ERR_NULL);

    *out=NULL;

    // Validate raw grid before creating board
    ValidationStatus stat = validator_check_grid(grid,n,rep);

    if (stat != VALID_OK) return stat;

    // Allocate an empty Sudoku board
    Sudoku *s = sudoku_create(n);
    if (!s) return fail(rep,VALID_ERR_NOMEM);


    // Insert all non-empty cells
    for (int i=0; i<n*n; i++) {
        if (grid[i]) { 
            SudokuStatus result = sudoku_set(s,i/n,i%n,grid[i]);

            // Unexpected failure despite successful validation
            if (result != SUDOKU_OK) {
                sudoku_destroy(s);
                return fail(rep, VALID_ERR_INTERNAL);
            }
        }
    }

    // Transfer ownership to caller
    *out = s;
    return fail(rep,VALID_OK);
}


//  =============================================================================================================
//  ----------------------------                    String Parsing               --------------------------------
//  =============================================================================================================

/*  Parse text-based SUDOKU puzzle

    Parameters:
        str - Input string containing exactly n*n characters
        n   - Board dimension (4, 9 or 16)
        out - Receives constructed Sudoku board
        rep - Optional validation report

    Supported characters:
        '.' or '0' - Empty cell
        '1' to '9' - Values 1 to 9
        'A' to 'G' - Values 10 to 16 (Uppercase and lowercase supported)

    Behaviour:
        - Checks string length.
        - Converts characters into numeric values.
        - Validates converted grid.
        - Creates Sudoku board on success.

    Returns:
        ValidationStatus
*/
ValidationStatus validator_parse_string(const char *str, int n, Sudoku **out, ValidationReport *rep) {
    ValidationReport local;

    if (!rep)
        rep = &local;

    memset(rep, 0, sizeof *rep);

    // Initialize output pointer.
    if (out)
        *out = NULL;

    // Validate required pointers.
    if (!str || !out)
        return fail(rep, VALID_ERR_NULL);

    // Check supported board dimension.
    if (!side_for(n))
        return fail(rep, VALID_ERR_SIZE);

    // Ensure exact input length.
    if (strlen(str) != (size_t)n * n)
        return fail(rep, VALID_ERR_FORMAT);

    // Temporary numeric grid.
    uint8_t grid[SUDOKU_MAX_N * SUDOKU_MAX_N];

    // Convert each character into a numeric cell value.
    for (int i = 0; i < n * n; i++) {

        char ch = str[i];
        int v;

        if (ch=='.' || ch=='0')         v=0;
        else if (ch>='1' && ch<='9')    v=ch-'0';
        else if (ch>='A' && ch<='G')    v=ch-'A'+10;
        else if (ch>='a' && ch<='g')    v=ch-'a'+10;
        else {
            add_cell(rep, i, n);
            return fail(rep, VALID_ERR_FORMAT);
        }

        grid[i] = (uint8_t)v;
    }

    // Validate and construct Sudoku board.
    return validator_load_grid(grid, n, out, rep);
}


//  =============================================================================================================
//  ----------------------------             Solution Verification               --------------------------------
//  =============================================================================================================

/*  Check whether a Sudoku board is completely solved.

    Parameters:
        s - Sudoku board

    Checks:
        - Board exists.
        - Every cell is filled.
        - No duplicate values exist.

    Important:
        Checks raw cell values independently of constraint masks.

    Returns:
        true  - Complete and conflict-free solution
        false - Invalid, incomplete or conflicting board
*/
bool validator_is_solved(const Sudoku *s){
    if (!s || !sudoku_is_complete(s)) {
        return false;
    }

    return validator_check_grid(s->cells, s->n,NULL) == VALID_OK;
}


//  =============================================================================================================
//  ----------------------------                Error Message                    --------------------------------
//  =============================================================================================================

/*  Convert validation status into readable message.

    Parameters:
        st - Validation status code

    Returns:
        Constant string describing the status.
*/
const char *validator_status_str(ValidationStatus st) {
    static const char *const msg[] = {
        "ok",
        "null pointer",
        "unsupported size",
        "bad format",
        "value out of range",
        "duplicate value",
        "out of memory",
        "internal error"
    };

    return (st >= 0 && st <= VALID_ERR_INTERNAL) ? msg[st] : "Unknown";
}
