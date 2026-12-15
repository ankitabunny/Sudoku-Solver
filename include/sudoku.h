// Checks whether file exist
#ifndef SUDOKU_H
#define SUDOKU_H

/*-----------------------    Purpose          ------------------------
    Define board representation and API used throughout the project


    Supported board types
        4x4 -> (2x2 subgrids)
        9x9 -> (3x3 subgrids)
        16x16 -> (4x4 subgrids)

    Design
        - Maintain row,column and box constraints
        - Use bitmasks to track used numbers
        - Provide common interface for all solving algorithms

*/

// Libraries
#include <stdbool.h>                // Contains bool(true,false)
#include <stdint.h>                 // Contains int types


/* ---------------       BitMask representation      ------------------------
    uint32_t gives required 16 bit for maximum required board size

    Bit conversion
        Bit 0 -> Number 1
        Bit 1 -> Number 2
    -----

    bit (v-1) set  ==> value v

    Number 1,3,5 are used   ==> Binary : 00000000000000000000000000010101
*/
typedef uint32_t SudokuMask;


/* ---------------      Error and Status codes      ------------------------
    Makes error message more readable
*/
typedef enum {
    SUDOKU_OK = 0,                  // Operation closed successfully
    SUDOKU_ERR_NULL,                // Required pointer arguments are NULL
    SUDOKU_ERR_RANGE,               // Row,Column or value is outside the valid range
    SUDOKU_ERR_OCCUPIED,            // Attempt to insert a value in already occupied cell
    SUDOKU_ERR_CONFLICT,            // Requested value already exist in row/col/sugrid
} SudokuStatus;


/* ------------         Sudoku Board Structure      -------------------------

    Structure maintains
        - Actual cell values
        - Number already used in each row,column,sub-grid
    
    No row,column,sub-grid may contain duplicate non-zero


    Memory : 
        - Structure and Arrays are maintained by sudoku_create() and sudoku_destroy()
    
    Callers should modify board content only through provided API
*/
typedef struct {
    // Supported values: 4,9,16
    uint8_t n;

    // Subgrid dimensions : 2,3,4
    uint8_t box;

    /*  ------------      Storage               ---------------------------
        Contain n*n elements

        Each cell contains
            0 -> Unoccupied cell
            1 to n -> Filled cell
        
        2-D board is represented by 1-D array for memeory management

        Cell index calculation:
            index = row*n + column
    */
    uint8_t *cells;

    /*  ------------    Row-constraint mask     ---------------------------
        Use to detect duplicate value without scanning every row in cell
        Contains n elements;

        row_used[r]  -> Contains all elements already in row r
    */
   SudokuMask *row_used;
   SudokuMask *col_used;
   SudokuMask *box_used;

   /*   ------------     Number of filled cells     -----------------------
        Valid range : 0 to n*n

        Update whenever filled board is filled or cleared
        For full board : filled=n*n;
   */
    int filled;

} Sudoku;

/*  ------------        Life Cycle Functions        ------------------------
    Function responsible for Sudoku Boards
    Creating, Copying, Destroying
*/

/*  ------------        Initialization              ------------------------
    Parametres : 
        n - Required board dimension (4,9,16)
    
    Returns :
        - Pointer to newly alloted Sudoku structure
        - NULL if dimension is invalid or memory fails
    
    Initial state :
        - All cells are empty  (filled = 0)
        - All constraints masks are zero
    
    Memory :
        Responsible for destroying the returned board using sudoku_destoryed
*/
Sudoku *sudoku_create(int n);

/*  ------------            Copying                 ------------------------
    Create independent copy of existing board

    Parameters:
        s - Pointer to source board

    Changes to clone must not affect the original board
    Must have it's own memory

    Useful for Backtracking, Algorithm testing, Puzzle generation
*/
Sudoku *sudoku_clone(const Sudoku *s);


#endif

/* Queries (no side effects). get returns -1 on bad args, 0 if empty. */
int        sudoku_get(const Sudoku *s, int r, int c);
int        sudoku_box_of(const Sudoku *s, int r, int c);
SudokuMask sudoku_candidates(const Sudoku *s, int r, int c); /* 0 if filled/bad */
bool       sudoku_can_place(const Sudoku *s, int r, int c, int v);
bool       sudoku_is_complete(const Sudoku *s);

/* Mutation. set validates everything; clear on an empty cell is a no-op. */
SudokuStatus sudoku_set(Sudoku *s, int r, int c, int v);
SudokuStatus sudoku_clear(Sudoku *s, int r, int c);

const char *sudoku_status_str(SudokuStatus st);

#endif
