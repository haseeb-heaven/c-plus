#include "gs.hp"
#include <stdlib.h>

/* Inspired by Goose 06_functions. C+ has no generics or function values, so
 * the same ideas are expressed with small typed functions and a class whose
 * methods use self/this. Original C+. */
class Employee {
    char name[12];
    char dept[8];
    int salary;

    Employee(const char *who, const char *group, int pay) {
        snprintf(this->name, sizeof(this->name), "%s", who);
        snprintf(this->dept, sizeof(this->dept), "%s", group);
        this->salary = pay;
    }

    int annual(void) {
        return this->salary * 12;
    }

    void give_raise(int amount) {
        this->salary += amount;
    }
};

static int twice_i(int x) {
    return x + x;
}

static double twice_d(double x) {
    return x + x;
}

static int span_i(int a, int b) {
    return a > b ? a - b : b - a;
}

static double span_d(double a, double b) {
    return a > b ? a - b : b - a;
}

static void describe_int(int x) {
    printf("functions int %d\n", x);
}

static void describe_float(double x) {
    printf("functions float %.1f\n", x);
}

static void describe_slice(const int *xs, int n) {
    printf("functions %d ints, first %d\n", n, n > 0 ? xs[0] : -1);
}

static int max_int(const int *xs, int n) {
    int best = xs[0];
    int i;
    for (i = 1; i < n; i++)
        if (xs[i] > best)
            best = xs[i];
    return best;
}

static int max_index(const int *xs, int n) {
    int best = 0;
    int i;
    for (i = 1; i < n; i++)
        if (xs[i] > xs[best])
            best = i;
    return best;
}

/* A hand-written early-exit loop replaces a callback with a return. */
static int first_multiple_of_7(int lo, int hi, int step) {
    int i = lo;
    while (i < hi) {
        if (i % 7 == 0)
            return i;
        i += step;
    }
    return -1;
}

static int by_name(const void *a, const void *b) {
    const Employee *x = (const Employee *)a;
    const Employee *y = (const Employee *)b;
    return strcmp(x->name, y->name);
}

static int by_salary_desc(const void *a, const void *b) {
    const Employee *x = (const Employee *)a;
    const Employee *y = (const Employee *)b;
    return (y->salary > x->salary) - (y->salary < x->salary);
}

int main(void) {
    int xs[6] = {4, 8, 15, 16, 23, 42};
    int gaps[5];
    int evens[6];
    int squares[6];
    int ne = 0;
    int ns = 0;
    int total = 0;
    int i;
    Employee staff[4];
    int budget = 0;
    int seen = 0;
    int below_ten = 0;

    printf("functions basics %d %.1f %d %.1f\n", twice_i(21), twice_d(1.5), span_i(3, 8),
           span_d(2.5, 1.0));
    describe_int(7);
    describe_float(2.5);
    describe_slice(xs, 6);
    describe_slice(xs + 2, 4);

    for (i = 0; i < 5; i++)
        gaps[i] = xs[i + 1] - xs[i];
    GS_PRINT_INTS("functions gaps", gaps, 5);
    printf("functions biggest gap %d at %d\n", max_int(gaps, 5), max_index(gaps, 5));
    printf("functions first_multiple %d %d\n", first_multiple_of_7(10, 40, 3),
           first_multiple_of_7(10, 12, 3));

    for (i = 0; i < 6; i++) {
        if (xs[i] < 10)
            below_ten++;
        if (xs[i] % 2 == 0)
            evens[ne++] = xs[i];
        squares[ns++] = xs[i] * xs[i];
        total += xs[i];
    }
    GS_PRINT_INTS("functions filter", evens, (size_t)ne);
    GS_PRINT_INTS("functions map", squares, (size_t)ns);
    printf("functions fold %d any=%d count=%d\n", total, xs[5] > 40, below_ten);

    staff[0] = Employee("ada", "eng", 120);
    staff[1] = Employee("grace", "eng", 135);
    staff[2] = Employee("linus", "ops", 90);
    staff[3] = Employee("ken", "ops", 95);
    {
        int best = 0;
        for (i = 1; i < 4; i++)
            if (staff[i].annual() > staff[best].annual())
                best = i;
        printf("functions top earner %s\n", staff[best].name);
    }
    qsort(staff, 4, sizeof(staff[0]), by_salary_desc);
    for (i = 0; i < 4; i++)
        printf("functions staff %s %s %d\n", staff[i].name, staff[i].dept, staff[i].salary);

    for (i = 0; i < 4; i++) {
        if (strcmp(staff[i].dept, "eng") == 0) {
            staff[i].give_raise(0);
            budget += staff[i].annual() / 12;
            seen++;
        }
    }
    printf("functions budget %d over %d people\n", budget, seen);
    qsort(staff, 4, sizeof(staff[0]), by_name);
    for (i = 0; i < 4; i++)
        printf("functions name %s\n", staff[i].name);
    return 0;
}
