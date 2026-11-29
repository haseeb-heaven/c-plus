/* C+ syntax 057: Vec2d value math with public fields and no raw allocation.
 * Build: c+ <file> --default --no-werror --sanitize=none -I. -o /tmp/syn
 * Expected stdout (exact):
 *   VELOCITY 3 4
 *   ADD 4 6
 *   SUBTRACT 2 2
 *   SCALE 6 8
 *   DOT 11
 *   LENGTH 5
 *   NORMAL 0.6 0.8
 */
#include "cplus/cplus.h"
#include "stdlib/vec_math.hp"

int main(void) {
    Vec2d velocity = Vec2d(3.0, 4.0);
    Vec2d drift = Vec2d(1.0, 2.0);

    Vec2d combined = velocity.add(drift);
    Vec2d remaining = velocity.subtract(drift);
    Vec2d doubled = velocity.scale(2.0);
    double projection = velocity.dot(drift);
    Vec2d direction = velocity.normalize();

    println("VELOCITY", velocity.x, velocity.y);
    println("ADD", combined.x, combined.y);
    println("SUBTRACT", remaining.x, remaining.y);
    println("SCALE", doubled.x, doubled.y);
    println("DOT", projection);
    println("LENGTH", velocity.length());
    println("NORMAL", direction.x, direction.y);
    return 0;
}
