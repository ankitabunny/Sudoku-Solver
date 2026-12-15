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
    if (!s) return ;

    free(s->cells);
    free(s->row_used);

    // Release the structure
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



int sudoku_get(const Sudoku *s, int r, int c) {
    return in_range(s, r, c) ? s->cells[r * s->n + c] : -1;
}

int sudoku_box_of(const Sudoku *s, int r, int c) {
    return (r / s->box) * s->box + (c / s->box);
}

SudokuMask sudoku_candidates(const Sudoku *s, int r, int c) {
    if (!in_range(s, r, c) || s->cells[r * s->n + c]) return 0;
    SudokuMask full = (1u << s->n) - 1u;
    SudokuMask used = s->row_used[r] | s->col_used[c]
                    | s->box_used[sudoku_box_of(s, r, c)];
    return full & ~used;
}

bool sudoku_can_place(const Sudoku *s, int r, int c, int v) {
    if (!in_range(s, r, c) || v < 1 || v > s->n) return false;
    return (sudoku_candidates(s, r, c) >> (v - 1)) & 1u;
}

bool sudoku_is_complete(const Sudoku *s) {
    return s && s->filled == s->n * s->n;
}

SudokuStatus sudoku_set(Sudoku *s, int r, int c, int v) {
    if (!s) return SUDOKU_ERR_NULL;
    if (!in_range(s, r, c) || v < 1 || v > s->n) return SUDOKU_ERR_RANGE;
    if (s->cells[r * s->n + c]) return SUDOKU_ERR_OCCUPIED;
    SudokuMask bit = 1u << (v - 1);
    int b = sudoku_box_of(s, r, c);
    if ((s->row_used[r] | s->col_used[c] | s->box_used[b]) & bit)
        return SUDOKU_ERR_CONFLICT;
    s->cells[r * s->n + c] = (uint8_t)v;
    s->row_used[r] |= bit; s->col_used[c] |= bit; s->box_used[b] |= bit;
    s->filled++;
    return SUDOKU_OK;
}

SudokuStatus sudoku_clear(Sudoku *s, int r, int c) {
    if (!s) return SUDOKU_ERR_NULL;
    if (!in_range(s, r, c)) return SUDOKU_ERR_RANGE;
    int v = s->cells[r * s->n + c];
    if (!v) return SUDOKU_OK;
    SudokuMask bit = ~(1u << (v - 1));
    s->cells[r * s->n + c] = 0;
    s->row_used[r] &= bit; s->col_used[c] &= bit;
    s->box_used[sudoku_box_of(s, r, c)] &= bit;
    s->filled--;
    return SUDOKU_OK;
}

const char *sudoku_status_str(SudokuStatus st) {
    static const char *const msg[] = {
        "ok", "null pointer", "out of range", "cell occupied", "conflict"
    };
    return (st >= 0 && st <= SUDOKU_ERR_CONFLICT) ? msg[st] : "unknown";
}
