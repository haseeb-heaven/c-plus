#include "gs.hp"

/* Inspired by the maze sample: shortest paths two ways on a flat byte grid.
 * Original C+ code. BFS uses a grow-only queue with a read head; Dijkstra
 * uses a bounded binary heap with a stable (cost, cell) order. No timing,
 * so the printed report is deterministic. */
#define MAZE_W 20
#define MAZE_H 12
#define MAZE_N (MAZE_W * MAZE_H)
#define HEAP_CAP 512
#define INF 1000000

static const char maze_text[] = "####################\n"
                                "#S.....#...........#\n"
                                "#.####.#.#########.#\n"
                                "#.#....#.#.......#.#\n"
                                "#.#.####.#.#####.#.#\n"
                                "#.#....~~~~~.....#.#\n"
                                "#.####.~~~~~.#####.#\n"
                                "#......~~~~~.......#\n"
                                "#.#####.####.#####.#\n"
                                "#..................#\n"
                                "#.#########.####.#E#\n"
                                "####################";

struct Entry {
    int cost;
    int at;
};

static int passable(const unsigned char *g, int x, int y) {
    if (x < 0 || y < 0 || x >= MAZE_W || y >= MAZE_H)
        return 0;
    return g[y * MAZE_W + x] != (unsigned char)'#';
}

static int step_cost(const unsigned char *g, int x, int y) {
    return g[y * MAZE_W + x] == (unsigned char)'~' ? 3 : 1;
}

static int find_char(const unsigned char *g, int c) {
    int i;
    for (i = 0; i < MAZE_N; i++)
        if ((int)g[i] == c)
            return i;
    return -1;
}

static int less(const struct Entry *a, const struct Entry *b) {
    return a->cost < b->cost || (a->cost == b->cost && a->at < b->at);
}

static void heap_push(struct Entry *h, int *n, struct Entry e) {
    int i = (*n)++;
    while (i > 0) {
        int p = (i - 1) / 2;
        if (!less(&e, &h[p]))
            break;
        h[i] = h[p];
        i = p;
    }
    h[i] = e;
}

static struct Entry heap_pop(struct Entry *h, int *n) {
    struct Entry top = h[0];
    struct Entry last = h[--(*n)];
    int i = 0;
    if (*n == 0)
        return top;
    while (2 * i + 1 < *n) {
        int c = 2 * i + 1;
        if (c + 1 < *n && less(&h[c + 1], &h[c]))
            c++;
        if (!less(&h[c], &last))
            break;
        h[i] = h[c];
        i = c;
    }
    h[i] = last;
    return top;
}

static void neighbours(int i, int *out) {
    out[0] = i - 1;
    out[1] = i + 1;
    out[2] = i - MAZE_W;
    out[3] = i + MAZE_W;
}

static int bfs(const unsigned char *g, int start, int goal, int *parent, int *queue) {
    int head = 0;
    int tail = 0;
    int nb[4];
    int k;
    queue[tail++] = start;
    parent[start] = start;
    while (head < tail) {
        int i = queue[head++];
        if (i == goal)
            break;
        neighbours(i, nb);
        for (k = 0; k < 4; k++) {
            int n = nb[k];
            if (n >= 0 && n < MAZE_N && parent[n] < 0 && passable(g, n % MAZE_W, n / MAZE_W)) {
                parent[n] = i;
                queue[tail++] = n;
            }
        }
    }
    {
        int steps = 0;
        int i = goal;
        while (i != start) {
            i = parent[i];
            steps++;
        }
        return steps;
    }
}

static int dijkstra(const unsigned char *g, int start, int goal, int *parent, int *dist,
                    struct Entry *heap) {
    int hn = 0;
    int k;
    for (k = 0; k < MAZE_N; k++)
        dist[k] = INF;
    dist[start] = 0;
    parent[start] = start;
    {
        struct Entry e;
        e.cost = 0;
        e.at = start;
        heap_push(heap, &hn, e);
    }
    while (hn > 0) {
        struct Entry e = heap_pop(heap, &hn);
        int i = e.at;
        int nb[4];
        if (e.cost > dist[i])
            continue;
        if (i == goal)
            break;
        neighbours(i, nb);
        for (k = 0; k < 4; k++) {
            int n = nb[k];
            int x;
            int y;
            int c;
            if (n < 0 || n >= MAZE_N)
                continue;
            x = n % MAZE_W;
            y = n / MAZE_W;
            if (!passable(g, x, y))
                continue;
            c = e.cost + step_cost(g, x, y);
            if (c < dist[n]) {
                struct Entry m;
                dist[n] = c;
                parent[n] = i;
                m.cost = c;
                m.at = n;
                heap_push(heap, &hn, m);
            }
        }
    }
    return dist[goal];
}

static int path_cost(const unsigned char *g, int start, int goal, const int *parent) {
    int cost = 0;
    int i = goal;
    while (i != start) {
        cost += step_cost(g, i % MAZE_W, i / MAZE_W);
        i = parent[i];
    }
    return cost;
}

static void show(const unsigned char *g, unsigned char *pic, int start, int goal,
                 const int *parent) {
    int i = goal;
    int y;
    for (y = 0; y < MAZE_N; y++)
        pic[y] = g[y];
    while (i != start) {
        i = parent[i];
        if (i != start)
            pic[i] = g[i] == (unsigned char)'~' ? (unsigned char)'o' : (unsigned char)'*';
    }
    for (y = 0; y < MAZE_H; y++) {
        int x;
        for (x = 0; x < MAZE_W; x++)
            putchar(pic[y * MAZE_W + x]);
        putchar('\n');
    }
}

int main(void) {
    managed unsigned char *g = cplus_new_array(unsigned char, MAZE_N);
    managed unsigned char *pic = cplus_new_array(unsigned char, MAZE_N);
    managed int *parent = cplus_new_array(int, MAZE_N);
    managed int *dist = cplus_new_array(int, MAZE_N);
    managed int *queue = cplus_new_array(int, MAZE_N);
    managed struct Entry *heap = cplus_new_array(struct Entry, HEAP_CAP);
    const char *p = maze_text;
    int n = 0;
    int start;
    int goal;
    int k;
    int steps;
    int cost;

    while (*p != 0) {
        if (*p != '\n' && n < MAZE_N)
            g[n++] = (unsigned char)*p;
        p++;
    }
    start = find_char(g, (int)'S');
    goal = find_char(g, (int)'E');
    if (start < 0 || goal < 0 || n != MAZE_N)
        return 1;
    printf("maze %dx%d, start %d,%d goal %d,%d\n", MAZE_W, MAZE_H, start % MAZE_W, start / MAZE_W,
           goal % MAZE_W, goal / MAZE_W);

    for (k = 0; k < MAZE_N; k++)
        parent[k] = -1;
    steps = bfs(g, start, goal, parent, queue);
    printf("maze BFS %d steps, cost %d with water at 3\n", steps,
           path_cost(g, start, goal, parent));
    show(g, pic, start, goal, parent);

    for (k = 0; k < MAZE_N; k++)
        parent[k] = -1;
    cost = dijkstra(g, start, goal, parent, dist, heap);
    printf("maze Dijkstra cost %d\n", cost);
    show(g, pic, start, goal, parent);
    return 0;
}
