#include <sudoku.h>

#include <stdlib.h>                         // calloc(),free()
#include <string.h>                         // memcpy()

//  ======================================================================
/*  ----------          Private Helper Functions        ------------------
        Used only inside source file
        Other module cannot call them directly
*/
//  ======================================================================


/*  -------------           Board Dimension             -----------------
    Determine dimension of Sudoku sub-grid

    Parameter :
        n - Dimension
    
    Return :
        2,3,4   - For 2x2,3x3,4x4 board
        0       - Board is unsupported
*/
static int box_side(int n) {
    switch(n) {
        case 4: return 2;
        case 9: return 3;
        case 16: return 4;
    }
    return 0;
}

/*  -------------       Valid Row and Column Number     -----------------
    Checks whether row or column number is valid

    Parameters : 
        s - Pointer to Sudoku Board
        r - Row index
        c - Column index
    
    Returns : 
        true -> Board exist and coordinates are valid
        false -> Otherwise
    
    Valid Range : 
        0 <= row,col < n
*/
static bool in_range(const Sudoku *s,int r,int c) {
    return s && (r>=0 && r<s->n) && (c>=0 && c < s->n);
}


//  ======================================================================
//  ----------              Memory Management           ------------------
//  ======================================================================

/*  -----------             Board Destruction           ------------------
    Destroy a board and release it's allocated memory
    Passing NULL is safe

    row_used,col_used,box_used points to same alloted memory
    So row_used is only freed
*/
void sudoku_destroy(Sudoku *s) {
    // NULL-safe: nothing to destroy.
    if (s == NULL)
        return;

    // Free dynamically allocated cell storage.
    free(s->cells);

    // Free the shared allocation containing:
    // row_used, col_used and box_used.
    free(s->row_used);

    // Free the Sudoku structure itself.
    free(s);
}

/*  ------------            Initialization              ------------------
    Create and initalize a new board

    Parameter : 
        n - Board dimension (4,9,16)
    
    Returns :
        Pointer to initialized board
        NULL if dimension is invalid or allocation fails
    
    Memory :
        - Sudoku Structure
        - n*n cells
        - 3*n constraint masks
    
    calloc() -> Initialize allocated memory to zero
*/
Sudoku *sudoku_create(int n) {
    // Dimension of subgrid dimension
    int b = box_side(n);

    if (!b) return NULL;

    // Initialize
    Sudoku *s = calloc(1,sizeof *s);

    if (!s) return NULL;

    // Allocate memory for n*n cells
    s->cells = calloc((size_t) n*n , sizeof *s->cells);

    // Allocate one memory block for constraint mask
    s->row_used = calloc((size_t) 3*n, sizeof *s->row_used);

    // If allocation fails, release everything
    if (!s->cells || !s->row_used) {
        sudoku_destroy(s);
        return NULL;
    }


    // Divide the memory
    // row -> [0,n-1],  col -> [n,2*n-1],   box -> [2*n.3*n-1]
    s->col_used = s->row_used+n;
    s->box_used = s->row_used+2*n;

    // Store board dimension
    s->n = (uint8_t)n;
    s->box = (uint8_t)b;

    return s;
}

/*  ------------                Copy                    ------------------
    Create independent copy of existing board

    Parameters : 
        s - Board
    
    Returns :
        Pointer to cloned board
        NULL if source is null or allocation fails
    
    memcpy() copy board data and constraint mask 
    Destination has seperate memory
*/
Sudoku *sudoku_clone(const Sudoku *s) {
    if (!s) return NULL;

    // Create new board with same dimension
    Sudoku *c = sudoku_create(s->n);
    if (!c) return NULL;

    // Copy n*n cells
    memcpy(c->cells,s->cells,(size_t)s->n * s->n);

    // Copy constraint masks
    memcpy(c->row_used,s->row_used, 3*(size_t) s->n * sizeof *s->row_used);

    // Copy filled cell numbers
    c->filled = s->filled;
    return c;
}


//  ======================================================================
//  ----------              Board Query Function        ------------------
//  ======================================================================

/*  --------------          Value stored at Cell        ------------------
    Parameters :
        s - Sudoku Board
        r - Row index
        c - Column index
    
    Returns : 
        -1 -> Invalid
        0  -> EMpty cell
        1 to n -> Stored value
    
    Indexing : 
        index = row * n + col
*/
int sudoku_get(const Sudoku *s,int r,int c) {
    if (!in_range(s,r,c)) return -1;
    return s->cells[r*s->n+c];
}

/*  --------------          Subgrid - Cell convert        ------------------
    Calculate which subgrid contain a cell
    It assumes valid input parameters so check before calling

    Parameters :
        s - Sudoku Board
        r - Row index
        c - Column index
    
    Formula :
        box_index = (r/box)*box +(c/box);
*/
int sudoku_box_of(const Sudoku *s,int r,int c) {
    return (r/ s->box) * (s->box) + (c/ s->box);
}

/*  -------------           Candidates Value            -------------------
    Calculate possible candidate value for an empty cell

    
    Parameters :
        s - Board
        r - Row index (0 to n-1)
        c - Column index (0 to n-1)
    
    Returns :
        Bitmask containing all the possible values
        0 if cell is occupied or argument is invalid

    Efficient as it uses bitwise operator rather than scanning the board
*/
SudokuMask sudoku_candidates(const Sudoku *s,int r,int c) {
    // Invalid positions
    if (!in_range(s,r,c)) return 0;

    // Already filled cells
    if (s->cells[r * s->n +c]) return 0;

    // Generate a mask containing all valid numbers
    // For n=9 -> full = 111111111  == 511
    SudokuMask full = (1u<< s->n) -1u;

    SudokuMask used = s->row_used[r] | s->col_used[c] | s->box_used[sudoku_box_of(s,r,c)];

    // Remove used numbers
    return full & ~used;
}

/*  -------------           Valid Placement             -------------------
    Check whether a particular value can be placed in a cell
    
    Parameters :
        s - Board
        r - Row index (0 to n-1)
        c - Column index (0 to n-1)
        v - Value to be placed (1 to n)
    
    Returns :
        true -> Legal Placement
        false -> Invalid position/value or constraint conflict
*/
bool sudoku_can_place(const Sudoku *s,int r, int c, int v) {
    // Valid coordinates
    if (!in_range(s,r,c)) return false;

    // Invalid value
    if (v<1 || v>s->n ) return false;

    SudokuMask cand = sudoku_candidates(s,r,c);
    return (cand >> (v-1)) &1u;
}


/*  --------------          Filled Board            ----------------
    Checks whether every cell is filled

    Parameters :
        s - Board

    Returns :
        true -> All cells are filled
        false -> Board is incomplete or pointer is invalid
    
    
    Do not guarantee Solution is correct or not that has to be checked seperately
*/
bool sudoku_is_complete(const Sudoku *s) {
    return s && s->filled == s->n *s->n;
}


//  ======================================================================
//  ----------       Board Modification Function        ------------------
//  ======================================================================

/*  --------------                  Set Value        ----------------
    Places value in empty cell

    Parameters :
        s - Board
        r - Row index (0 to n-1)
        c - Column index (0 to n-1)
        v - Value to be placed (1 to n)
    
    Returns:
        Sudoku Status

    Board must remain consistent after successful calls
    Board is modified only after all validation succeed
*/
SudokuStatus sudoku_set(Sudoku *s,int r, int c, int v) {
    // Null pointer
    if (!s) return SUDOKU_ERR_NULL;

    // Validate coordinates
    if (!in_range(s,r,c)) return SUDOKU_ERR_RANGE;
    if (v<1 || v> s->n) return SUDOKU_ERR_RANGE;

    // Ensure empty cell
    if (s->cells[r*s->n + c]) return SUDOKU_ERR_OCCUPIED;

    // Generate bitmask
    SudokuMask bit = 1u << (v-1);

    // Determine subgrid
    int b=sudoku_box_of(s,r,c);


    // Check if value exist in row,col,box
    if ((s->row_used[r] | s->col_used[c] | s->box_used[b]) & bit) return SUDOKU_ERR_CONFLICT;

    // Store value
    s->cells[r*s->n+c] = (uint8_t)v;

    // Update constraint mask
    s->row_used[r] |= bit;
    s->col_used[c] |= bit;
    s->box_used[b] |= bit;
    s->filled++;

    return SUDOKU_OK;
}

/*  --------------                  Reset Value        ----------------
    Places value in empty cell

    Parameters :
        s - Board
        r - Row index (0 to n-1)
        c - Column index (0 to n-1)
    
    Returns:
        Sudoku Status

    Board must remain consistent after successful calls
    Clearing assumes board invariant is maintained
    Passing an empty cell should be successful no-op
*/
SudokuStatus sudoku_clear(Sudoku *s, int r, int c) {
    // Null pointer
    if (!s) return SUDOKU_ERR_NULL;

    // Validate coordinates
    if (!in_range(s,r,c)) return SUDOKU_ERR_RANGE;
    
    // Existing cell value
    int v = s->cells[r * s->n +c];

    // Already empty cell
    if (!v) return SUDOKU_OK;

    // Generate new bit mask
    SudokuMask bit = ~(1u << (v-1));

    // Clear constraint masks
    s->row_used[r] &= bit;
    s->col_used[c] &= bit;

    int b= sudoku_box_of(s,r,c);
    s->box_used[b] &= bit;

    // Mark cell as empty
    s->cells[r*s->n + c] =0;
    s->filled--;

    return SUDOKU_OK;
}


//  ======================================================================
//  ----------              ERROR Messages              ------------------
//  ======================================================================
const char *sudoku_status_str(SudokuStatus st) {
    static const char *const msg[] = {
        "ok", "null pointer", "out of range", "cell occupied", "conflict"
    };
    return (st >= 0 && st <= SUDOKU_ERR_CONFLICT) ? msg[st] : "unknown";
}
