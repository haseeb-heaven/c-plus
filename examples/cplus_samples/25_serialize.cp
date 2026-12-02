#include "gs.hp"

/* Inspired by the serialization sample: links stored as self-relative byte
 * offsets make the image its own file format. Original C+ code. Loading
 * verifies framing and every link before it becomes an index; no real file
 * is touched, so the report stays deterministic. */
#define NODE_CAP 32
#define WORD_CAP 24
#define REC 36 /* word[24] + count[4] + left[4] + right[4] */
#define IMG_CAP 2048

struct SNode {
    char word[WORD_CAP];
    int count;
    int left;
    int right;
};

static void put32(unsigned char *p, int v) {
    unsigned int u = (unsigned int)v;
    p[0] = (unsigned char)(u & 255u);
    p[1] = (unsigned char)((u / 256u) & 255u);
    p[2] = (unsigned char)((u / 65536u) & 255u);
    p[3] = (unsigned char)((u / 16777216u) & 255u);
}

static int get32(const unsigned char *p) {
    unsigned int u = (unsigned int)p[0] + (unsigned int)p[1] * 256u + (unsigned int)p[2] * 65536u +
                     (unsigned int)p[3] * 16777216u;
    return (int)u;
}

static int insert(struct SNode *pool, int *used, const char *word) {
    int at;
    int parent = -1;
    int left = 0;
    if (*used == 0)
        at = 0;
    else {
        at = 0;
        for (;;) {
            int c = strcmp(word, pool[at].word);
            int child;
            if (c == 0) {
                pool[at].count++;
                return at;
            }
            parent = at;
            left = c < 0;
            child = left ? pool[at].left : pool[at].right;
            if (child >= 0) {
                at = child;
                continue;
            }
            at = *used;
            break;
        }
    }
    if (at == *used) {
        snprintf(pool[at].word, WORD_CAP, "%s", word);
        pool[at].count = 1;
        pool[at].left = -1;
        pool[at].right = -1;
        if (parent >= 0) {
            if (left)
                pool[parent].left = at;
            else
                pool[parent].right = at;
        }
        (*used)++;
    }
    return at;
}

static int lookup(const struct SNode *pool, int used, const char *word) {
    int at = 0;
    if (used == 0)
        return 0;
    for (;;) {
        int c = strcmp(word, pool[at].word);
        int next;
        if (c == 0)
            return pool[at].count;
        next = c < 0 ? pool[at].left : pool[at].right;
        if (next < 0)
            return 0;
        at = next;
    }
}

static int depth(const struct SNode *pool, int at) {
    int d = 0;
    int l = pool[at].left;
    int r = pool[at].right;
    if (l >= 0)
        d = depth(pool, l);
    if (r >= 0) {
        int rd = depth(pool, r);
        if (rd > d)
            d = rd;
    }
    return d + 1;
}

static int save(const struct SNode *pool, int used, unsigned char *img) {
    int i;
    put32(img, used);
    for (i = 0; i < used; i++) {
        unsigned char *p = img + 4 + i * REC;
        int k;
        for (k = 0; k < WORD_CAP; k++)
            p[k] = (unsigned char)pool[i].word[k];
        put32(p + WORD_CAP, pool[i].count);
        put32(p + WORD_CAP + 4, pool[i].left < 0 ? -1 : 4 + pool[i].left * REC);
        put32(p + WORD_CAP + 8, pool[i].right < 0 ? -1 : 4 + pool[i].right * REC);
    }
    return 4 + used * REC;
}

/* Framing: an exact number of whole records. Links: -1 or the start of a
 * record in this image. A rejected image never becomes a tree. */
static int verify(const unsigned char *img, int n, int *used) {
    int count;
    int bytes;
    int i;
    if (n < 4)
        return 0;
    count = get32(img);
    if (count < 0 || count > NODE_CAP)
        return 0;
    bytes = 4 + count * REC;
    if (bytes != n)
        return 0;
    for (i = 0; i < count; i++) {
        const unsigned char *p = img + 4 + i * REC;
        int k;
        for (k = 0; k < WORD_CAP; k++)
            if (p[k] == 0)
                break;
        if (k == WORD_CAP)
            return 0;
        if (get32(p + WORD_CAP) < 0)
            return 0;
        if (get32(p + WORD_CAP + 4) >= 0) {
            int at = get32(p + WORD_CAP + 4);
            if (at < 4 || at >= bytes || (at - 4) % REC != 0)
                return 0;
        }
        if (get32(p + WORD_CAP + 8) >= 0) {
            int at = get32(p + WORD_CAP + 8);
            if (at < 4 || at >= bytes || (at - 4) % REC != 0)
                return 0;
        }
    }
    *used = count;
    return 1;
}

static void load(struct SNode *pool, const unsigned char *img, int used) {
    int i;
    for (i = 0; i < used; i++) {
        const unsigned char *p = img + 4 + i * REC;
        int k;
        for (k = 0; k < WORD_CAP; k++)
            pool[i].word[k] = (char)p[k];
        pool[i].word[WORD_CAP - 1] = 0;
        pool[i].count = get32(p + WORD_CAP);
        {
            int l = get32(p + WORD_CAP + 4);
            int r = get32(p + WORD_CAP + 8);
            pool[i].left = l < 0 ? -1 : (l - 4) / REC;
            pool[i].right = r < 0 ? -1 : (r - 4) / REC;
        }
    }
}

int main(void) {
    managed struct SNode *tree = cplus_new_array(struct SNode, NODE_CAP);
    managed struct SNode *loaded = cplus_new_array(struct SNode, NODE_CAP);
    managed unsigned char *image = cplus_new_array(unsigned char, IMG_CAP);
    managed unsigned char *bad = cplus_new_array(unsigned char, IMG_CAP);
    const char *words[12] = {"alice",           "rabbit",   "down",       "alice", "think",
                             "curiosity",       "rabbit",   "wonderland", "down",  "alice",
                             "nonexistentword", "curiosity"};
    const char *queries[6] = {"alice", "rabbit", "down", "think", "curiosity", "missing"};
    int used = 0;
    int nused = 0;
    int n;
    int i;
    int same = 1;
    int ok;

    for (i = 0; i < 12; i++)
        insert(tree, &used, words[i]);
    n = save(tree, used, image);
    printf("serialize image %d bytes = %d nodes x %d + 4\n", n, used, REC);
    ok = verify(image, n, &nused);
    load(loaded, image, nused);
    printf("serialize loaded %d, %d nodes, same size %d\n", ok, nused, nused == used);
    for (i = 0; i < 6; i++) {
        int a = lookup(tree, used, queries[i]);
        int b = lookup(loaded, nused, queries[i]);
        if (a != b)
            same = 0;
        printf("serialize   %s = %d\n", queries[i], b);
    }
    printf("serialize answers match %d, depth %d = %d\n", same, depth(loaded, 0), depth(tree, 0));

    for (i = 0; i < n; i++)
        bad[i] = image[i];
    put32(bad + 4 + WORD_CAP + 4, 999999); /* a link to nowhere */
    nused = 0;
    printf("serialize tampered link %d, nodes %d\n", verify(bad, n, &nused), nused);
    for (i = 0; i < n; i++)
        bad[i] = image[i];
    bad[4 + WORD_CAP + 2] ^= 0x01u; /* inside a count: still a tree */
    nused = 0;
    ok = verify(bad, n, &nused);
    printf("serialize edited count %d, still a tree %d\n", ok, nused == used);
    nused = 0;
    printf("serialize truncated %d, extended %d, empty %d %d, no prefix %d\n",
           verify(image, n - 1, &nused), verify(image, n + 1, &nused), verify(image, 0, &nused),
           nused, verify(image + 4, n - 4, &nused));
    return 0;
}
