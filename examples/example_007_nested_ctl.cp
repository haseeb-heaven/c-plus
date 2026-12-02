#include "stdlib/ctl/ctl.hp"

int main(void) {
    vector<string<arena>, data_stack> labels;
    string<arena> a = "alpha";
    string<arena> b = "beta";
    labels.push(a);
    labels.push(b);
    {
        string<arena> got;
        got = labels.at(1u);
        println("count={} item1={}", labels.length(), got.c_str());
    }
    return 0;
}
