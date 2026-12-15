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



//  =========================================================================
/*  ------------        Life Cycle Functions        ------------------------
    Function responsible for Sudoku Boards
    Creating, Copying, Destroying
*/
//  =========================================================================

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


/*  ------------            Destroy                 ------------------------
    Release alloted memory associated with Sudoku Board

    Parameter :
        s - Board to destroy

    Behaviour : 
        Frees cells, row_used, col_used, box_used, board
    
    Passing NULL is safe and perform no operation
*/
void sudoku_destroy(Sudoku *s);


//  ==================================================================
/*  ---------------         Query Function          ------------------
    Retrive board information without modifying the Sudoku
*/
//  ==================================================================

/*  --------------          Get Function            -----------------
    Parameters :
        s - Board
        r - Row index (0 to n-1)
        c - Column index (0 to n-1)
    
    Returns :
        -1 -> Invalid argument
        0 -> Empty
        1 to n -> Value stored in cell
*/
int sudoku_get(const Sudoku *s,int r, int c);

/*  --------------          Subgrid Index           ----------------
    Parameters :
        s - Board
        r - Row index (0 to n-1)
        c - Column index (0 to n-1)
    
    Returns :
        0 to n-1 -> Subgrid index
        -1 -> Invalid argument
    
    Formula :
        box_index = (r/box)*box + (c/box)
*/
int sudoku_box_of(const Sudoku *s,int r, int c);

/*  --------------          Candidates              ----------------
    Calculates all valid candidates of an empty cell

    Parameters :
        s - Board
        r - Row index (0 to n-1)
        c - Column index (0 to n-1)
    
    Returns :
        Bitmask containing all the possible values
        0 if cell is occupied or argument is invalid
*/
SudokuMask sudoku_candidates(const Sudoku *s, int r, int c);

/*  --------------          Valid Placements        ----------------
    Check whether a value can be placed in specified cell
    This function do not modify the board

    Parameters :
        s - Board
        r - Row index (0 to n-1)
        c - Column index (0 to n-1)
        v - Value to be placed (1 to n)
    
    Returns :
        true -> Legal Placement
        false -> Invalid position/value or constraint conflict
*/
bool sudoku_can_place(const Sudoku *s,int r, int c, int v);

/*  --------------          Filled Board            ----------------
    Checks whether every cell is filled

    Parameters :
        s - Board

    Returns :
        true -> All cells are filled
        false -> Board is incomplete or pointer is invalid
    
    
    Do not guarantee Solution is correct or not that has to be checked seperately
*/
bool sudoku_is_complete(const Sudoku *s);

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
*/
SudokuStatus sudoku_set(Sudoku *s,int r, int c, int v);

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
SudokuStatus sudoku_clear(Sudoku *s, int r, int c);

//  ======================================================================
//  ----------              ERROR Messages              ------------------
//  ======================================================================
const char *sudoku_status_str(SudokuStatus st);
#endif
