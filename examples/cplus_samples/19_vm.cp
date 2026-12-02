#include "gs.hp"

/* Inspired by the stack-machine sample: hand-assembled bytecode, a flat
 * instruction array, a bounded operand stack and a dispatch loop with index
 * jumps. Original C+ code; no function pointers or dynamic decoding. */
#define CODE_CAP 32
#define STACK_CAP 32
#define LOCALS_CAP 8

enum {
    OP_PUSH,
    OP_LOAD,
    OP_STORE,
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DUP,
    OP_JUMP,
    OP_JZ,
    OP_PRINT,
    OP_HALT
};

struct Ins {
    int op;
    int arg;
};

static const char *op_name(int op) {
    switch (op) {
    case OP_PUSH:
        return "push";
    case OP_LOAD:
        return "load";
    case OP_STORE:
        return "store";
    case OP_ADD:
        return "add";
    case OP_SUB:
        return "sub";
    case OP_MUL:
        return "mul";
    case OP_DUP:
        return "dup";
    case OP_JUMP:
        return "jump";
    case OP_JZ:
        return "jz";
    case OP_PRINT:
        return "print";
    default:
        return "halt";
    }
}

static int has_arg(int op) {
    return op == OP_PUSH || op == OP_LOAD || op == OP_STORE || op == OP_JUMP || op == OP_JZ;
}

static void disassemble(const struct Ins *code, int n) {
    int i;
    for (i = 0; i < n; i++) {
        printf("vm %3d  %s", i, op_name(code[i].op));
        if (has_arg(code[i].op))
            printf(" %d", code[i].arg);
        putchar('\n');
    }
}

static int run(const struct Ins *code, int n, int *stack, int *locals) {
    int pc = 0;
    int sp = 0;
    int steps = 0;
    while (pc < n) {
        struct Ins ins;
        int a;
        int b;
        ins.op = code[pc].op;
        ins.arg = code[pc].arg;
        pc++;
        steps++;
        switch (ins.op) {
        case OP_PUSH:
            stack[sp++] = ins.arg;
            break;
        case OP_LOAD:
            stack[sp++] = locals[ins.arg];
            break;
        case OP_STORE:
            locals[ins.arg] = stack[--sp];
            break;
        case OP_ADD:
            b = stack[--sp];
            a = stack[--sp];
            stack[sp++] = a + b;
            break;
        case OP_SUB:
            b = stack[--sp];
            a = stack[--sp];
            stack[sp++] = a - b;
            break;
        case OP_MUL:
            b = stack[--sp];
            a = stack[--sp];
            stack[sp++] = a * b;
            break;
        case OP_DUP: {
            unsigned int top;
            if (sp == 0)
                break;
            top = (unsigned int)(sp - 1);
            a = stack[top];
            stack[sp++] = a;
            break;
        }
        case OP_JUMP:
            pc = ins.arg;
            break;
        case OP_JZ:
            if (stack[--sp] == 0)
                pc = ins.arg;
            break;
        case OP_PRINT:
            printf("vm   out: %d\n", stack[--sp]);
            break;
        default:
            return steps;
        }
    }
    return steps;
}

static void emit(struct Ins *code, int *n, int op, int arg) {
    code[*n].op = op;
    code[*n].arg = arg;
    (*n)++;
}

int main(void) {
    managed struct Ins *countdown = cplus_new_array(struct Ins, CODE_CAP);
    managed struct Ins *fact = cplus_new_array(struct Ins, CODE_CAP);
    managed int *stack = cplus_new_array(int, STACK_CAP);
    managed int *locals = cplus_new_array(int, LOCALS_CAP);
    managed int *stack2 = cplus_new_array(int, STACK_CAP);
    managed int *locals2 = cplus_new_array(int, LOCALS_CAP);
    int nc = 0;
    int nf = 0;
    int steps;

    emit(countdown, &nc, OP_PUSH, 3);
    emit(countdown, &nc, OP_STORE, 0);
    emit(countdown, &nc, OP_LOAD, 0);
    emit(countdown, &nc, OP_JZ, 10); /* patched below, like a second pass */
    emit(countdown, &nc, OP_LOAD, 0);
    emit(countdown, &nc, OP_PRINT, 0);
    emit(countdown, &nc, OP_LOAD, 0);
    emit(countdown, &nc, OP_PUSH, 1);
    emit(countdown, &nc, OP_SUB, 0);
    emit(countdown, &nc, OP_STORE, 0);
    emit(countdown, &nc, OP_JUMP, 2);
    emit(countdown, &nc, OP_HALT, 0);
    countdown[3].arg = 11;
    printf("vm countdown:\n");
    disassemble(countdown, nc);
    steps = run(countdown, nc, stack, locals);
    printf("vm ran %d instructions\n", steps);

    emit(fact, &nf, OP_PUSH, 1);
    emit(fact, &nf, OP_STORE, 1); /* accumulator */
    emit(fact, &nf, OP_PUSH, 10);
    emit(fact, &nf, OP_STORE, 0); /* counter */
    emit(fact, &nf, OP_LOAD, 0);  /* loop head */
    emit(fact, &nf, OP_JZ, 15);
    emit(fact, &nf, OP_LOAD, 1);
    emit(fact, &nf, OP_LOAD, 0);
    emit(fact, &nf, OP_MUL, 0);
    emit(fact, &nf, OP_STORE, 1);
    emit(fact, &nf, OP_LOAD, 0);
    emit(fact, &nf, OP_PUSH, 1);
    emit(fact, &nf, OP_SUB, 0);
    emit(fact, &nf, OP_STORE, 0);
    emit(fact, &nf, OP_JUMP, 4);
    emit(fact, &nf, OP_LOAD, 1);
    emit(fact, &nf, OP_PRINT, 0);
    emit(fact, &nf, OP_HALT, 0);
    printf("vm factorial:\n");
    disassemble(fact, nf);
    steps = run(fact, nf, stack2, locals2);
    printf("vm ran %d instructions\n", steps);
    printf("vm an instruction is %zu bytes: tag plus largest operand\n", sizeof(struct Ins));
    return 0;
}
