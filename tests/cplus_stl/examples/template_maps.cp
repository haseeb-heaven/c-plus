#include <cplus/stl.h>

int main(void) {
    unordered_map<int, double, arena> hashed;
    hashed.set(2, 2.5); hashed.set(1, 1.5); hashed.set(2, 3.5);
    hashed.insert(5, 5.5); hashed.erase(5);
    double found = 0.0;
    int hashed_ok = hashed.len() == 2u && hashed.get(2) == 3.5 && hashed.find(1, &found) && found == 1.5 && hashed.contains(2);

    unordered_map<double, int, arena> hashed_fp;
    hashed_fp.set(-0.0, 11);
    hashed_fp.set(0.0, 22);
    int fp_found = 0;
    bool fp_lookup_ok = hashed_fp.find(-0.0, &fp_found) && fp_found == 22 && hashed_fp.get(-0.0) == 22;
    bool fp_dup_ok = hashed_fp.size() == 1u && hashed_fp.contains(0.0) && hashed_fp.contains(-0.0) && hashed_fp.get(0.0) == 22;
    int hashed_fp_ok = hashed_fp.len() == 1u && fp_lookup_ok && fp_dup_ok;

    flat_map<int, double, stack> flat;
    flat.set(2, 2.5); flat.set(1, 1.5); flat.set(2, 3.5);
    int flat_ok = flat.len() == 2u && flat.get(2) == 3.5 && flat.first() == 1 && flat.last() == 2;

    flat_multimap<int, int, scope> multi;
    multi.set(2, 20); multi.set(1, 10); multi.set(2, 21);
    int multi_ok = multi.len() == 3u && multi.remove(2) == 2 && multi.pop() == 1 && multi.is_empty();

    swiss_map<int, double, data_stack> swiss;
    swiss.set(3, 3.5); swiss.set(1, 1.5);
    int swiss_ok = swiss.len() == 2u && swiss.get(3) == 3.5 && swiss.contains(1);

    hash_map<int, double, arena> hash;
    hash.set(4, 4.5); hash.set(2, 2.5); hash.set(4, 8.5);
    int hash_ok = hash.len() == 2u && hash.get(4) == 8.5 && hash.contains(2);

    int values[4] = {7, 8, 9, 10};
    span<int> view(values, 3);
    view.set(1, 11);
    int view_ok = view.len() == 3u && view.get(1) == 11 && view.find(9) == 2 && view.contains(7);

    string_view<char> text = "hello";
    int text_ok = text.len() == 5u && text.get(1) == 'e' && text.find("ll") == 2 && text.contains("lo") &&
                  text.starts_with("he") && text.ends_with("lo") && !text.starts_with("x") && !text.ends_with("x");

    printf("MAPS hashed=%d hashed_fp=%d flat=%d multi=%d swiss=%d hash=%d view=%d text=%d\n", hashed_ok, hashed_fp_ok, flat_ok, multi_ok, swiss_ok, hash_ok, view_ok, text_ok);
    return 0;
}
