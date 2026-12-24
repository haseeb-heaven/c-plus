/* MUST BE REJECTED in STRICT mode.
 *
 * The C+ FFI boundary cannot prove the extent of a raw pointer parameter, so
 * subscripting it is unsafe.  build/c+ -fsyntax-only --strict must fail with
 * "[CPLUS-FFI] ... unverifiable extent"; no diagnostic may be suppressed. */
int i252_ffi_neg_sum(const int *p, int n)
{
    int total = 0;
    for (int i = 0; i < n; ++i) {
        total += p[i];
    }
    return total;
}

int main(void) { return 0; }
