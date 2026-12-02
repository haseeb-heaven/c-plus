#include "gs.hp"

/* Inspired by the Huffman sample: count frequencies, merge the two lightest
 * nodes into one tree, read codes off the tree, pack bits and decode them.
 * Original C+ code. Tree links are integer indices into one managed array,
 * and the heap order uses (weight, index) so every run is identical. */
#define TEXT_MAX 1024
#define NODE_CAP 600
#define HEAP_CAP 600
#define CODE_BITS 32

struct HNode {
    int weight;
    int sym;
    int left;
    int right;
};

struct Code {
    uint32_t bits;
    int len;
};

/* Constant masks avoid variable-count shifts, which C+ requires to be
 * provably in range. Every code here is at most 32 bits. */
static const uint32_t bit_mask[32] = {
    1u,        2u,        4u,        8u,         16u,        32u,        64u,         128u,
    256u,      512u,      1024u,     2048u,      4096u,      8192u,      16384u,      32768u,
    65536u,    131072u,   262144u,   524288u,    1048576u,   2097152u,   4194304u,    8388608u,
    16777216u, 33554432u, 67108864u, 134217728u, 268435456u, 536870912u, 1073741824u, 2147483648u};

static const char text[] =
    "it was the best of times, it was the worst of times, it was the age of wisdom, "
    "it was the age of foolishness, it was the epoch of belief, it was the epoch of "
    "incredulity, it was the season of light, it was the season of darkness, it was "
    "the spring of hope, it was the winter of despair, we had everything before us, "
    "we had nothing before us, we were all going direct to heaven, we were all going "
    "direct the other way";

static int less(const struct HNode *nodes, int a, int b) {
    if (nodes[a].weight != nodes[b].weight)
        return nodes[a].weight < nodes[b].weight;
    return a < b;
}

static void heap_push(struct HNode *nodes, int *heap, int *n, int v) {
    int i = (*n)++;
    while (i > 0) {
        int p = (i - 1) / 2;
        if (!less(nodes, v, heap[p]))
            break;
        heap[i] = heap[p];
        i = p;
    }
    heap[i] = v;
}

static int heap_pop(struct HNode *nodes, int *heap, int *n) {
    int top = heap[0];
    int last = heap[--(*n)];
    int i = 0;
    if (*n == 0)
        return top;
    while (2 * i + 1 < *n) {
        int c = 2 * i + 1;
        if (c + 1 < *n && less(nodes, heap[c + 1], heap[c]))
            c++;
        if (!less(nodes, heap[c], last))
            break;
        heap[i] = heap[c];
        i = c;
    }
    heap[i] = last;
    return top;
}

static void assign(const struct HNode *nodes, int at, uint32_t bits, int len, struct Code *codes) {
    if (nodes[at].sym >= 0) {
        codes[nodes[at].sym].bits = bits;
        codes[nodes[at].sym].len = len;
        return;
    }
    assign(nodes, nodes[at].left, bits << 1, len + 1, codes);
    assign(nodes, nodes[at].right, (bits << 1) | 1u, len + 1, codes);
}

static void print_bits(uint32_t bits, int len) {
    int k;
    for (k = len - 1; k >= 0; k--) {
        unsigned int sh = (unsigned int)k & 31u;
        putchar((bits & bit_mask[sh]) ? '1' : '0');
    }
}

int main(void) {
    managed int *freq = cplus_new_array(int, 256);
    managed struct HNode *nodes = cplus_new_array(struct HNode, NODE_CAP);
    managed int *heap = cplus_new_array(int, HEAP_CAP);
    managed struct Code *codes = cplus_new_array(struct Code, 256);
    managed unsigned char *packed = cplus_new_array(unsigned char, TEXT_MAX);
    managed unsigned char *out = cplus_new_array(unsigned char, TEXT_MAX);
    const char *symbols = "aeiost ,";
    int text_len = (int)strlen(text);
    int distinct = 0;
    int used = 0;
    int hn = 0;
    int i;
    int c;
    int k;
    int root;
    int nbits = 0;
    int nout = 0;
    int cur;

    for (i = 0; i < 256; i++)
        freq[i] = 0;
    for (i = 0; i < text_len; i++)
        freq[(unsigned char)text[i]]++;
    for (i = 0; i < 256; i++) {
        if (freq[i] > 0) {
            nodes[used].weight = freq[i];
            nodes[used].sym = i;
            nodes[used].left = -1;
            nodes[used].right = -1;
            heap_push(nodes, heap, &hn, used++);
            distinct++;
        }
    }
    printf("huffman %d distinct symbols in %d bytes\n", distinct, text_len);

    while (hn > 1) {
        int a = heap_pop(nodes, heap, &hn);
        int b = heap_pop(nodes, heap, &hn);
        nodes[used].weight = nodes[a].weight + nodes[b].weight;
        nodes[used].sym = -1;
        nodes[used].left = a;
        nodes[used].right = b;
        heap_push(nodes, heap, &hn, used);
        used++;
    }
    root = heap_pop(nodes, heap, &hn);
    printf("huffman %d nodes, %zu bytes of tree\n", used, (size_t)used * sizeof(nodes[0]));

    for (i = 0; i < 256; i++) {
        codes[i].bits = 0u;
        codes[i].len = 0;
    }
    assign(nodes, root, 0u, 0, codes);
    for (i = 0; symbols[i] != 0; i++) {
        char label[8];
        c = (unsigned char)symbols[i];
        if (c == ' ')
            snprintf(label, sizeof(label), "space");
        else
            snprintf(label, sizeof(label), "%c", (char)c);
        printf("huffman %s x %d: ", label, freq[c]);
        print_bits(codes[c].bits, codes[c].len);
        putchar('\n');
    }

    for (i = 0; i < text_len; i++) {
        uint32_t code_bits;
        c = (unsigned char)text[i];
        code_bits = codes[c].bits;
        k = codes[c].len;
        while (k > 0) {
            unsigned int src;
            unsigned int dst;
            k--;
            src = (unsigned int)k & 31u;
            dst = 7u - (unsigned int)(nbits % 8);
            if (nbits % 8 == 0)
                packed[nbits / 8] = 0u;
            if ((code_bits & bit_mask[src]) != 0u)
                packed[nbits / 8] |= (unsigned char)bit_mask[dst];
            nbits++;
        }
    }
    printf("huffman %d bits = %d bytes; %d%% of the original\n", nbits, (nbits + 7) / 8,
           ((nbits + 7) / 8 * 100) / text_len);

    cur = root;
    for (i = 0; i < nbits; i++) {
        unsigned int sh = 7u - (unsigned int)(i % 8);
        int bit = (packed[i / 8] & (unsigned char)bit_mask[sh]) != 0u ? 1 : 0;
        cur = bit == 0 ? nodes[cur].left : nodes[cur].right;
        if (nodes[cur].sym >= 0) {
            out[nout++] = (unsigned char)nodes[cur].sym;
            cur = root;
        }
    }
    printf("huffman round trip ok: %d\n", nout == text_len);
    printf("huffman first 40: ");
    for (i = 0; i < 40 && i < nout; i++)
        putchar(out[i]);
    putchar('\n');
    return 0;
}
