/* C+_007_GenericViews.cp - ADVANCED: Vec(T)/Slice(T) style generic wrappers
 * plus stdlib string / string_view. Build: c+ <file> --default --sanitize=none
 * Expected stdout (exact): GEN 2 22 11 alpha 5 1 -1
 */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/string.hp"

/* Plain-C generic layer: C+ lowers before preprocessing, so macros emit
 * structs and static inline helpers (the same shape as stdlib/vector.hp). */
#define GEN_DEF(T)                                                                                 \
    typedef struct Gen_##T {                                                                       \
        T cell[8];                                                                                 \
        int used;                                                                                  \
    } Gen_##T;                                                                                     \
    typedef struct View_##T {                                                                      \
        const T *cell;                                                                             \
        int used;                                                                                  \
    } View_##T;                                                                                    \
    static inline int Gen_##T##_push(Gen_##T *v, T x) {                                            \
        if (v->used >= 8)                                                                          \
            return -1;                                                                             \
        v->cell[v->used++] = x;                                                                    \
        return 0;                                                                                  \
    }                                                                                              \
    static inline View_##T Gen_##T##_view(const Gen_##T *v) {                                      \
        View_##T s;                                                                                \
        s.cell = v->cell;                                                                          \
        s.used = v->used;                                                                          \
        return s;                                                                                  \
    }                                                                                              \
    static inline int View_##T##_get(const View_##T *s, int i, T *out) {                           \
        if (i < 0 || i >= s->used)                                                                 \
            return -1;                                                                             \
        *out = s->cell[i];                                                                         \
        return 0;                                                                                  \
    }
GEN_DEF(int)

#define Vec(T) Gen_##T
#define Slice(T) View_##T
#define Vec_push(T, v, x) Gen_##T##_push((v), (x))
#define Vec_view(T, v) Gen_##T##_view(v)
#define Slice_get(T, s, i, out) View_##T##_get((s), (i), (out))

int main(void) {
    Vec(int) v;
    v.used = 0;
    Vec_push(int, &v, 11);
    Vec_push(int, &v, 22);
    Slice(int) s = Vec_view(int, &v);
    int first = -1, last = -1, refused = 0;
    Slice_get(int, &s, 0, &first);
    Slice_get(int, &s, 1, &last);
    int rc = Slice_get(int, &s, 9, &refused);
    string text = string("alpha");
    string_view view = text.to_view();
    printf("GEN %d %d %d %s %d %d %d\n", v.used, last, first, view.data(), (int)view.size(),
           view.is_valid_utf8(), rc);
    text.drop();
    return 0;
}
