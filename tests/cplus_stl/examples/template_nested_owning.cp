/* End-to-end nested owning STL container test (#260):
 * - vector<string<arena>, data_stack>
 * - vector<vector<int, stack>, arena>
 * - map<int, vector<int, stack>, arena>
 * - unordered_map<const char *, vector<int>, data_stack>
 * - Allocation-failure injection & rollback
 */
#include "stdlib/ctl/ctl.hp"
#include <stdio.h>
#include <string.h>

int main(void) {
    /* 1. vector<string<arena>, data_stack> */
    vector<string<arena>, data_stack> vs;
    string<arena> s1 = "alpha";
    string<arena> s2 = "beta";
    string<arena> s3 = "gamma";
    if (vs.push(s1) != 0 || vs.push(s2) != 0 || vs.push(s3) != 0) return 1;
    if (vs.length() != 3u) return 2;
    {
        string<arena> g0;
        g0 = vs.at(0u);
        if (strcmp(g0.c_str(), "alpha") != 0) return 3;
    }
    {
        string<arena> g2;
        g2 = vs.at(2u);
        if (strcmp(g2.c_str(), "gamma") != 0) return 4;
    }
    vs.set(1u, s3);
    {
        string<arena> g1;
        g1 = vs.at(1u);
        if (strcmp(g1.c_str(), "gamma") != 0) return 5;
    }
    if (vs.erase(1u) != 0 || vs.length() != 2u) return 6;

    /* 2. vector<vector<int, stack>, arena> */
    vector<vector<int, stack>, arena> vv;
    vector<int, stack> row1;
    vector<int, stack> row2;
    row1.push(10);
    row1.push(20);
    row2.push(30);
    row2.push(40);
    row2.push(50);
    if (vv.push(row1) != 0 || vv.push(row2) != 0) return 10;
    if (vv.length() != 2u) return 11;
    {
        vector<int, stack> r0;
        vector<int, stack> r1;
        r0 = vv.at(0u);
        r1 = vv.at(1u);
        if (r0.length() != 2u || r1.at(2u) != 50) return 11;
    }

    /* Mutate inner vector and overwrite via set(). */
    row1.push(99);
    vv.set(0u, row1);
    {
        vector<int, stack> r0;
        r0 = vv.at(0u);
        if (r0.length() != 3u || r0.at(2u) != 99) return 12;
    }

    /* Alloc failure injection on nested vector push. */
    cplus_ctl_inject_alloc_failure(1);
    if (vv.push(row2) != -1) return 13;
    cplus_ctl_inject_alloc_failure(0);
    if (vv.length() != 2u) return 14;
    {
        vector<int, stack> r1;
        r1 = vv.at(1u);
        if (r1.at(1u) != 40) return 14;
    }

    /* 3. map<int, vector<int, stack>, arena> */
    map<int, vector<int, stack>, arena> mv;
    if (!mv.set(7, row1) || !mv.set(9, row2)) return 20;
    if (!mv.contains(7)) return 21;
    {
        vector<int, stack> m7;
        vector<int, stack> m9;
        m7 = mv.at(7);
        m9 = mv.get(9);
        if (m7.length() != 3u || m9.at(2u) != 50) return 21;
    }
    vector<int, stack> found;
    if (!mv.find(7, &found) || found.at(0u) != 10) return 22;

    /* Overwrite existing map entry cleanly. */
    if (!mv.set(7, row2)) return 23;
    {
        vector<int, stack> m7;
        m7 = mv.at(7);
        if (m7.length() != 3u || m7.at(0u) != 30) return 23;
    }

    /* Alloc failure injection on map.set. */
    cplus_ctl_inject_alloc_failure(1);
    if (mv.set(11, row1) != 0) return 24;
    cplus_ctl_inject_alloc_failure(0);
    if (mv.contains(11)) return 25;

    /* 4. unordered_map<const char *, vector<int>, data_stack> */
    unordered_map<const char *, vector<int>, data_stack> umv;
    vector<int> iv;
    iv.push(101);
    iv.push(202);
    if (!umv.set("pair", iv)) return 30;
    if (!umv.contains("pair")) return 31;
    {
        vector<int> got;
        got = umv.at("pair");
        if (got.at(1u) != 202) return 31;
    }
    /* Overwrite & erase in unordered_map to exercise entry_free (#260). */
    vector<int> iv2;
    iv2.push(303);
    if (!umv.set("pair", iv2)) return 32;
    {
        vector<int> got2;
        got2 = umv.at("pair");
        if (got2.length() != 1u || got2.at(0u) != 303) return 33;
    }
    if (!umv.erase("pair") || umv.contains("pair")) return 34;

    /* 5. map<int, vector<string<arena>, data_stack>, arena> deep-clone isolation */
    map<int, vector<string<arena>, data_stack>, arena> mvs;
    if (!mvs.set(1, vs)) return 35;
    vs.set(0u, s2);
    {
        vector<string<arena>, data_stack> copy_vs;
        copy_vs = mvs.at(1);
        string<arena> first_s;
        first_s = copy_vs.at(0u);
        if (strcmp(first_s.c_str(), "alpha") != 0) return 36;
    }

    /* 6. Issue #272 regressions:
     *    - repeated set() releases replaced elements & preserves on OOM
     *    - empty last()/back() fail cleanly without SIZE_MAX underflow
     *    - map.find(NULL) & OOM preserve caller state
     *    - map.values(NULL, 0/nonzero) & OOM partial-clone safety
     */
    for (int iter = 0; iter < 16; ++iter) {
        vs.set(0u, s1);
        vs.set(0u, s3);
    }
    cplus_ctl_inject_alloc_failure(1);
    vs.set(0u, s2);
    cplus_ctl_inject_alloc_failure(0);
    {
        string<arena> kept;
        kept = vs.at(0u);
        if (strcmp(kept.c_str(), "gamma") != 0) return 37;
    }

    {
        vector<string<arena>, data_stack> empty_vs;
        int caught_last = 0;
        int caught_back = 0;
        try {
            string<arena> x;
            x = empty_vs.last();
            (void)x;
        } catch (Exception e) {
            caught_last = (e.code == CPLUS_EXIT_BOUNDS);
        }
        try {
            string<arena> y;
            y = empty_vs.back();
            (void)y;
        } catch (Exception e) {
            caught_back = (e.code == CPLUS_EXIT_BOUNDS);
        }
        if (!caught_last || !caught_back) return 38;
    }

    {
        vector<int, stack> *null_out = (vector<int, stack> *)0;
        if (mv.find(7, null_out) != 0) return 39;
        cplus_ctl_inject_alloc_failure(1);
        if (mv.find(7, &found) != 0) return 40;
        cplus_ctl_inject_alloc_failure(0);
        if (found.length() == 0u || found.at(0u) != 10) return 41;

        if (mv.values(null_out, 0u) != 0u) return 42;
        if (mv.values(null_out, 4u) != 0u) return 43;
    }
    {
        vector<int, stack> out_val;
        cplus_ctl_inject_alloc_failure(1);
        size_t partial = mv.values(&out_val, 1u);
        cplus_ctl_inject_alloc_failure(0);
        if (partial != 0u) return 44;
        size_t got_n = mv.values(&out_val, 1u);
        if (got_n != 1u || out_val.length() == 0u)
            return 45;
    }

    /* Explicit cleanup in reverse order. */
    mvs.drop();
    umv.drop();
    mv.drop();
    vv.drop();
    vs.drop();

    printf("NESTED_OWNING_OK\n");
    return 0;
}
