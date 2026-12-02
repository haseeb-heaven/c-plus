#include "gs.hp"

/* Inspired by Goose 10_sudoku: backtracking with bitmask sets and a
 * fewest-candidates heuristic. Original C+ code; one flat state struct and
 * no allocation anywhere. */
struct Board {
    unsigned char cells[81];
    unsigned int rows[9];
    unsigned int cols[9];
    unsigned int boxes[9];
};

static const unsigned int digit_bit[10] = {0u, 2u, 4u, 8u, 16u, 32u, 64u, 128u, 256u, 512u};

static struct Board board;
static long long guesses = 0;

static int box_of(int i) {
    return (i / 27) * 3 + (i % 9) / 3;
}

static void place(int i, int d) {
    board.cells[i] = (unsigned char)d;
    board.rows[i / 9] |= digit_bit[d];
    board.cols[i % 9] |= digit_bit[d];
    board.boxes[box_of(i)] |= digit_bit[d];
}

static void unplace(int i, int d) {
    board.cells[i] = 0u;
    board.rows[i / 9] &= ~digit_bit[d];
    board.cols[i % 9] &= ~digit_bit[d];
    board.boxes[box_of(i)] &= ~digit_bit[d];
}

static unsigned int candidates(int i) {
    unsigned int used = board.rows[i / 9] | board.cols[i % 9] | board.boxes[box_of(i)];
    return ~used & 0x3FEu; /* digits 1..9 */
}

static void parse(const char *text) {
    int i = 0;
    int k;
    for (k = 0; k < 81; k++) {
        board.cells[k] = 0u;
    }
    for (k = 0; k < 9; k++) {
        board.rows[k] = 0u;
        board.cols[k] = 0u;
        board.boxes[k] = 0u;
    }
    while (*text != 0 && i < 81) {
        char c = *text++;
        if (c >= '1' && c <= '9') {
            place(i, c - '0');
            i++;
        } else if (c == '.' || c == '0')
            i++;
    }
}

static int solve(void) {
    int best = -1;
    int bestn = 10;
    int i;
    unsigned int cands;
    for (i = 0; i < 81; i++) {
        int n;
        if (board.cells[i] != 0)
            continue;
        n = __builtin_popcount(candidates(i));
        if (n < bestn) {
            best = i;
            bestn = n;
        }
    }
    if (best < 0)
        return 1;
    if (bestn == 0)
        return 0;
    cands = candidates(best);
    for (i = 1; i <= 9; i++) {
        if ((cands & digit_bit[i]) == 0u)
            continue;
        guesses++;
        place(best, i);
        if (solve())
            return 1;
        unplace(best, i);
    }
    return 0;
}

static void show(void) {
    int r;
    int c;
    for (r = 0; r < 9; r++) {
        printf("sudoku ");
        for (c = 0; c < 9; c++) {
            int d = board.cells[r * 9 + c];
            putchar(d == 0 ? '.' : d + 48);
            if (c == 2 || c == 5)
                printf(" | ");
            else if (c < 8)
                putchar(' ');
        }
        putchar('\n');
        if (r == 2 || r == 5)
            printf("sudoku ------+-------+------\n");
    }
}

static void run(const char *name, const char *puzzle) {
    int ok;
    parse(puzzle);
    printf("sudoku %s:\n", name);
    show();
    guesses = 0;
    ok = solve();
    printf("sudoku %s after %lld guesses: %s\n", name, guesses, ok ? "solved" : "no solution");
    show();
}

int main(void) {
    run("easy",
        "53..7....6..195....98....6.8...6...34..8.3..17...2...6.6....28....419..5....8..79");
    run("hard",
        "8..........36......7..9.2...5...7.......457.....1...3...1....68..85...1..9....4..");
    run("sparse",
        "...8.1..........435............7.8........1...2..3....6......75..34........2..6..");
    return 0;
}
