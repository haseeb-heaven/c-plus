#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

typedef struct pair {
    int key;
    const char *value;
} pair;

static size_t pair_hash(pair *value) {
    return (size_t)value->key;
}

static int pair_equal(pair *left, pair *right) {
    return left->key == right->key;
}

#define POD
#define NOT_INTEGRAL
#define T pair
#include <ctl/unordered_map.h>

int main(void) {
    umap_pair map = umap_pair_init(pair_hash, pair_equal);
    umap_pair_it it;
    int found = -1;

    it = umap_pair_insert_or_assign(&map, (pair){1, "old"});
    assert(!umap_pair_it_done(&it));
    it = umap_pair_insert_or_assign(&map, (pair){1, "new"});
    assert(!umap_pair_it_done(&it));
    it = umap_pair_find(&map, (pair){1, NULL});
    assert(!umap_pair_it_done(&it));
    assert(strcmp(umap_pair_it_ref(&it)->value, "new") == 0);

    it = umap_pair_insert_or_assign_found(&map, (pair){1, "newer"}, &found);
    assert(found == 1);
    assert(!umap_pair_it_done(&it));
    it = umap_pair_find(&map, (pair){1, NULL});
    assert(strcmp(umap_pair_it_ref(&it)->value, "newer") == 0);

    it = umap_pair_insert_or_assign_found(&map, (pair){2, "second"}, &found);
    assert(found == 0);
    assert(!umap_pair_it_done(&it));
    pair *stable = umap_pair_it_ref(&it);
    for (int key = 3; key < 100; ++key)
        umap_pair_insert_or_assign(&map, (pair){key, "growth"});
    it = umap_pair_find(&map, (pair){2, NULL});
    assert(umap_pair_it_ref(&it) == stable);
    assert(map.size == 99);
    umap_pair_free(&map);
    puts("ctl_unordered_map: ok");
    return 0;
}
