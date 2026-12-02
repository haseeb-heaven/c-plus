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

    /* Explicit cleanup in reverse order. */
    mvs.drop();
    umv.drop();
    mv.drop();
    vv.drop();
    vs.drop();

    printf("NESTED_OWNING_OK\n");
    return 0;
}
