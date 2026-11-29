/* C+ syntax 056: Vec3d is a plain value type with clean constructor syntax.
 * Header-only math; no manual allocation appears in user code.
 * Build: c+ <file> --default --no-werror --sanitize=none -I. -o /tmp/syn
 * Expected stdout (exact):
 *   POSITION 10 44.5 55.6
 *   ADD 11 46.5 58.6
 *   SUBTRACT 9 42.5 52.6
 *   SCALE 20 89 111.2
 *   DOT 265.8
 *   CROSS 22.3 25.6 -24.5
 *   LENGTH 5
 *   NORMAL 0.6 0.8 0
 */
#include "cplus/cplus.h"
#include "stdlib/vec_math.hp"

int main(void) {
    Vec3d position = Vec3d(10.0, 44.5, 55.6);
    Vec3d offset = Vec3d(1.0, 2.0, 3.0);
    Vec3d axis = Vec3d(3.0, 4.0, 0.0);

    Vec3d shifted = position.add(offset);
    Vec3d reduced = position.subtract(offset);
    Vec3d doubled = position.scale(2.0);
    double overlap = position.dot(offset);
    Vec3d perpendicular = position.cross(offset);
    Vec3d unit_axis = axis.normalize();

    println("POSITION", position.x, position.y, position.z);
    println("ADD", shifted.x, shifted.y, shifted.z);
    println("SUBTRACT", reduced.x, reduced.y, reduced.z);
    println("SCALE", doubled.x, doubled.y, doubled.z);
    println("DOT", overlap);
    println("CROSS", perpendicular.x, perpendicular.y, perpendicular.z);
    println("LENGTH", axis.length());
    println("NORMAL", unit_axis.x, unit_axis.y, unit_axis.z);
    return 0;
}
