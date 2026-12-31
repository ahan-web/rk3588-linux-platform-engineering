#include "intervals.h"
#undef NDEBUG
#include <assert.h>
#include <string.h>

static int matches(const char *error, const char *expected)
{
    return error && !strcmp(error, expected);
}

int main(void)
{
    Totals t;
    assert(!summarize(trace, 5, &t));
    assert(t.a == 12 && t.b == 6 && t.covered == 15 && t.span == 50);
    assert(t.repeats == 1 && t.transitions == 1 && t.empty == 1);
    Sample later[] = {trace[0], trace[2], trace[3], trace[4], trace[4], trace[4]};
    assert(!summarize(later, 6, &t));
    assert(t.a == 12 && t.b == 6 && t.covered == 15 && t.span == 50 && t.repeats == 2);

    Sample pair[] = {trace[0], {2,10,20,10,0,0,0}};
    assert(!summarize(pair, 2, &t));
    assert(t.a == 9 && t.b == 2 && t.covered == 20 && t.span == 20);
    pair[1] = (Sample){1,0,10,10,0,8,2};
    assert(matches(summarize(pair, 2, &t), "conflicting reread"));
    Sample changed[] = {{1,0,11,10,0,9,2}, {1,0,10,9,0,9,2},
                        {1,0,10,10,1,9,2}, {1,0,10,10,0,9,3}};
    for (size_t i = 0; i < sizeof changed / sizeof changed[0]; ++i) {
        pair[1] = changed[i];
        assert(matches(summarize(pair, 2, &t), "conflicting reread"));
    }
    pair[0].valid = 9;
    pair[1] = (Sample){1,1,10,9,0,9,2};
    assert(matches(summarize(pair, 2, &t), "conflicting reread"));
    pair[0] = trace[0];
    pair[1] = (Sample){2,9,19,10,0,8,3};
    assert(matches(summarize(pair, 2, &t), "out of order or overlapping intervals"));
    Sample empty = {1,0,10,0,0,20,10};
    assert(matches(summarize(&empty, 1, &t), "no valid observation"));
    assert(summarize(NULL, 0, &t));
    pair[1] = (Sample){3,10,20,10,0,0,1};
    assert(matches(summarize(pair, 2, &t), "missing sequence without a time gap"));
    pair[1] = (Sample){3,20,30,10,0,0,0};
    assert(!summarize(pair, 2, &t) && t.covered == 20 && t.span == 30);
    pair[1].a = -1;
    assert(summarize(pair, 2, &t));
    pair[1].a = 0;
    pair[1].valid = 11;
    assert(summarize(pair, 2, &t));

    Sample large[] = {{1,0,1,1,0,INT64_MAX,0}, {2,1,2,1,0,INT64_MAX,0},
                      {INT64_MAX,3,4,1,0,1,0}};
    assert(!summarize(large, 3, &t) && t.a == UINT64_MAX);
    large[2].a = 2;
    assert(matches(summarize(large, 3, &t), "raw count overflow"));
    for (size_t i = 0; i < 3; ++i) {
        large[i].b = large[i].a;
        large[i].a = 0;
    }
    assert(matches(summarize(large, 3, &t), "raw count overflow"));
    assert(t.a == UINT64_MAX && t.b == 0 && t.covered == 3 && t.span == 4);
    return 0;
}
