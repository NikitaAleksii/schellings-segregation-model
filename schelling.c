#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>

/*
 * Prints the current state of the board to standard output.
 * The board is stored as a one-dimensional array in row-major order.
 *
 * Parameters:
 *   board  - pointer to the board buffer
 *   rows   - number of rows in the board
 *   cols   - number of columns in the board
 */
void print_board(char *board, int *rows, int *cols)
{
    for (int i = 0; i < *rows; i++)
    {
        for (int j = 0; j < *cols; j++)
        {
            char currentChar = board[i * (*cols) + j];
            printf("%c", currentChar);
        }
        printf("\n");
    }
}

/*
 * Reads a configuration file and constructs the initial board.
 * All cells are initialized as empty (' '), then populated with
 * '$' and '.' agents at the specified coordinates.
 *
 * The function also reads simulation parameters such as number of
 * iterations and satisfaction threshold. Invalid input or memory
 * allocation failures cause the program to terminate with an error.
 *
 * Parameters:
 *   inFile     - open input file containing board configuration
 *   rows       - output: number of rows
 *   cols       - output: number of columns
 *   iterations - output: number of simulation iterations
 *   threshold  - output: satisfaction threshold
 *
 * Returns:
 *   pointer to a newly allocated board (caller must free)
 */
char *build_board(FILE *inFile, int *rows, int *cols,
                  int *iterations, double *threshold)
{
    // Read board dimensions
    if (fscanf(inFile, "%d %d", rows, cols) != 2)
    {
        printf("Incorrect Rows/Cols\n");
        exit(2);
    }

    // Read number of simulation iterations
    if (fscanf(inFile, "%d", iterations) != 1)
    {
        printf("Incorrect Iterations\n");
        exit(2);
    }

    // Read satisfaction threshold
    if (fscanf(inFile, "%lf", threshold) != 1)
    {
        printf("Incorrect Threshold\n");
        exit(2);
    }

    // Initialize board as a flat array
    int size = (*rows) * (*cols);
    char *board = malloc(sizeof(char) * size);

    if (!board)
    {
        printf("Memory error\n");
        exit(3);
    }

    // Initialize all cells as empty
    for (int i = 0; i < size; i++)
    {
        board[i] = ' ';
    }

    // Number of cells to be initialized to $
    int numDollars;
    if (fscanf(inFile, "%d", &numDollars) != 1)
    {
        printf("Incorrect number of dollars\n");
        free(board);
        exit(2);
    }

    // Initialize those cells to $
    for (int i = 0; i < numDollars; i++)
    {
        int m, n;
        if (fscanf(inFile, "%d %d", &m, &n) != 2)
        {
            printf("Incorrect Row/Column\n");
            free(board);
            exit(2);
        }
        if (m < 0 || m >= *rows || n < 0 || n >= *cols)
        {
            printf("Incorrect Row/Column\n");
            free(board);
            exit(2);
        }

        board[m * (*cols) + n] = '$';
    }

    // Number of cells to be initialized to .
    int numDots;
    if (fscanf(inFile, "%d", &numDots) != 1)
    {
        printf("Incorrect number of dots\n");
        free(board);
        exit(2);
    }

    // Initialize those cells to .
    for (int i = 0; i < numDots; i++)
    {
        int m, n;
        if (fscanf(inFile, "%d %d", &m, &n) != 2)
        {
            printf("Incorrect Row/Column\n");
            free(board);
            exit(2);
        }
        if (m < 0 || m >= *rows || n < 0 || n >= *cols)
        {
            printf("Incorrect Row/Column\n");
            free(board);
            exit(2);
        }

        if (board[m * (*cols) + n] != ' ')
        {
            printf("Incorrect Row/Column\n");
            free(board);
            exit(2);
        }

        board[m * (*cols) + n] = '.';
    }

    return board;
}

/*
 * Determines whether each agent on the board is satisfied or dissatisfied.
 * For each occupied cell, the function examines neighboring cells and
 * computes the fraction of same-type agents.
 *
 * Status encoding in the returned array:
 *   '0' - empty cell
 *   '1' - satisfied agent
 *   '2' - dissatisfied agent
 *
 * If at least one agent is dissatisfied, *is_dissatisfied is set to 1.
 *
 * Parameters:
 *   board            - current board state
 *   rows             - number of rows
 *   cols             - number of columns
 *   threshold        - satisfaction threshold
 *   is_dissatisfied  - output flag indicating dissatisfaction
 *
 * Returns:
 *   newly allocated status array (caller must free)
 */
char *compute_agent_status(char *board, int rows, int cols,
                           double threshold, int *is_dissatisfied)
{
    // Allocate status array
    char *newAgents = malloc(sizeof(char) * cols * rows);

    if (!newAgents)
    {
        printf("Memory error\n");
        exit(3);
    }

    for (int row = 0; row < rows; row++)
    {
        for (int col = 0; col < cols; col++)
        {
            int index = row * cols + col;
            char ch = board[index];
            if (ch == ' ')
            {
                newAgents[index] = '0';
                continue;
            }

            // Clamp neighborhood bounds to board edges
            int lowerRow = (row > 0) ? row - 1 : row;
            int higherRow = (row + 1 < rows) ? row + 1 : row;
            int lowerCol = (col > 0) ? col - 1 : col;
            int higherCol = (col + 1 < cols) ? col + 1 : col;

            double dollars = 0.0;
            double dots = 0.0;

            // Count neighboring agents
            for (int i = lowerRow; i <= higherRow; i++)
            {
                for (int j = lowerCol; j <= higherCol; j++)
                {
                    if (i == row && j == col)
                        continue;
                    char temp = board[i * cols + j];
                    if (temp == '$')
                    {
                        dollars++;
                    }
                    else if (temp == '.')
                    {
                        dots++;
                    }
                }
            }

            // Default ratio if no neighbors
            double ratio = 1.0;
            if (dots + dollars > 0.0)
            {
                // Same-type neighbor ratio
                ratio = (ch == '$')
                            ? dollars / (dots + dollars)
                            : dots / (dots + dollars);
            }

            // Classify agent satisfaction
            if (ratio >= threshold)
            {
                newAgents[index] = '1';
            }
            else
            {
                newAgents[index] = '2';
                *is_dissatisfied = 1;
            }
        }
    }
    return newAgents;
}

/*
 * Moves each dissatisfied agent to the next available empty cell.
 * The board is scanned linearly, and movement wraps around if needed.
 * Changes are applied directly to the board.
 *
 * Parameters:
 *   board   - board modified in place
 *   agents  - status array ('0', '1', '2')
 *   rows    - number of rows
 *   cols    - number of columns
 */
void move_dissatisfied_agents(char *board, char *agents,
                              int rows, int cols)
{
    int size = rows * cols;

    for (int i = 0; i < size; i++)
    {
        // Skip empty and satisfied cells
        if (agents[i] != '2')
            continue;

        for (int j = 1; j < size; j++)
        {
            int index = (i + j) % size;

            if (board[index] == ' ')
            {
                // Move agent
                board[index] = board[i];
                board[i] = ' ';
                break;
            }
        }
    }
}

/*
 * Entry point for the Schelling segregation simulation.
 * Parses command-line arguments, builds the initial board,
 * runs the simulation, and prints output based on verbosity.
 *
 * Usage:
 *   ./schelling <filename> <verbosity>
 *
 * Verbosity:
 *   0 - no output
 *   1 - final board only
 *   2 - animated output
 *
 * Returns:
 *   0 on success; exits with an error code on failure
 */
int main(int argc, char *argv[])
{
    // Validate command-line arguments
    if (argc != 3)
    {
        printf(
            "# ERROR: Incorrect number of arguments\n"
            "Usage: ./schelling <filename> <verbosity>\n"
            "  <filename>  configuration file\n"
            "  <verbosity> 0 (no output), 1 (final output), 2 (animated output)\n");
        exit(1);
    }

    // Open configuration file
    FILE *input_file = fopen(argv[1], "r");
    if (!input_file)
    {
        printf("ERROR: File not found\n");
        exit(1);
    }

    int rows, cols;
    int max_iterations;
    int verbosity = atoi(argv[2]);

    // Reject non-numeric verbosity
    if (verbosity == 0 && argv[2][0] != '0')
    {
        printf("ERROR: Invalid verbosity level\n");
        exit(1);
    }

    if (verbosity != 0 && verbosity != 1 && verbosity != 2)
    {
        printf("ERROR: Invalid verbosity level\n");
        exit(1);
    }

    double satisfaction_threshold;
    int has_dissatisfied_agents = 0;

    // Build initial board
    char *board = build_board(
        input_file,
        &rows,
        &cols,
        &max_iterations,
        &satisfaction_threshold);

    // Initial satisfaction computation
    char *agent_status = compute_agent_status(
        board,
        rows,
        cols,
        satisfaction_threshold,
        &has_dissatisfied_agents);

    // Main simulation loop
    for (int step = 0; step < max_iterations; step++)
    {
        if (!has_dissatisfied_agents)
            break;

        has_dissatisfied_agents = 0;

        move_dissatisfied_agents(board, agent_status, rows, cols);
        free(agent_status);

        agent_status = compute_agent_status(
            board,
            rows,
            cols,
            satisfaction_threshold,
            &has_dissatisfied_agents);

        // Animated output
        if (verbosity == 2)
        {
            if (step != max_iterations - 1)
                system("clear");

            print_board(board, &rows, &cols);
            usleep(200000);
        }
    }

    if (verbosity == 1)
    {
        print_board(board, &rows, &cols);
    }

    fclose(input_file);
    free(board);
    free(agent_status);

    return 0;
}