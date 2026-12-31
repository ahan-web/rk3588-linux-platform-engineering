#include "check_map.h"
#undef NDEBUG
#include <assert.h>

int main(void)
{
    const Span banks[] = {{0, 8}, {12, 20}, {24, 28}, {32, 36}};
    const Span normal[] = {{3, 8}, {12, 15}, {19, 20}};
    Map usable = {banks, 2};
    Span r = {19, 21};
    Map request = {&r, 1};
    assert(check_map(usable, usable, (Map){normal, 3}, NULL) == 0);
    assert(check_map(usable, usable, request, NULL) ==
           (OUTSIDE_DECLARED | OUTSIDE_ACCESSIBLE));
    assert(check_map((Map){banks, 1}, usable, (Map){normal, 1}, NULL) == EXCLUDED);

    const Span phantom[] = {{0, 8}, {12, 24}};
    r = (Span){20, 22};
    assert(check_map((Map){phantom, 2}, usable, request, NULL) ==
           (PHANTOM | OUTSIDE_ACCESSIBLE));
    for (size_t n = 4; n >= 2; --n) {
        int64_t top = banks[n - 1].end;
        r = (Span){top - 1, top};
        assert(check_map((Map){banks, n}, usable, request, NULL) ==
               (n == 2 ? 0 : PHANTOM | OUTSIDE_ACCESSIBLE));
    }

    const Span parts[] = {{4, 6}, {0, 3}, {2, 4}};
    r = (Span){1, 6};
    Map split = {parts, 3};
    assert(!check_map(split, split, request, NULL));
    split.count = 2;
    assert(check_map(split, split, request, NULL) ==
           (OUTSIDE_DECLARED | OUTSIDE_ACCESSIBLE));
    r = (Span){INT64_MAX - 1, INT64_MAX};
    assert(!check_map(request, request, request, NULL));
    assert(check_map(usable, usable, (Map){0}, NULL) == INVALID_MAP);
    const Span invalid[] = {{2, 2}, {4, 2}, {-1, 1}};
    for (size_t i = 0; i < 3; ++i)
        assert(check_map(usable, usable, (Map){invalid + i, 1}, NULL) == INVALID_MAP);
    puts("map tests passed");
    return 0;
}
