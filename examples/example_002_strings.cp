#include "stdlib/ctl/string.hp"

int main(void) {
    string<arena> msg = "hello";
    msg.append(" c+");
    println("text={} len={}", msg.c_str(), msg.length());
    return 0;
}
