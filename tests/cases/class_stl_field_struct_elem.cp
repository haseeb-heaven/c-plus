/* A policy container's element type may be a typedef declared in the same
 * file, both as a class field and as a local. The generated container wrapper
 * has to follow the element typedef and still precede the class field. */
#include <stdio.h>
#include "stdlib/ctl/vector.hp"

typedef struct Point { int x; int y; } Point;

class Path {
    vector<Point, arena> points;

    void add(int x, int y) {
        Point point;
        point.x = x;
        point.y = y;
        this->points.push(point);
    }
    int sum_x(void) {
        int total = 0;
        int index;
        for (index = 0; index < (int)this->points.size(); index++)
            total += this->points[index].x;
        return total;
    }
};

int main(void) {
    Path path = Path();
    path.add(3, 1);
    path.add(4, 2);

    vector<Point, pool> local;
    Point point;
    point.x = 5;
    point.y = 5;
    local.push(point);

    printf("path %d local %d\n", path.sum_x(), local[0].x);
    return path.sum_x() == 7 && local[0].x == 5 ? 0 : 1;
}
