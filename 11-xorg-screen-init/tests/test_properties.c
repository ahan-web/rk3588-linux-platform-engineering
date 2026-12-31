#include "properties.h"
#undef NDEBUG
#include <assert.h>
#include <string.h>

static int matches(const char *error, const char *expected)
{
    return error && !strcmp(error, expected);
}

int main(void)
{
    Pair pairs[2];
    size_t n;
    assert(!check_properties(&mixed, pairs, 2, &n));
    assert(n == 2 && mixed.count - n == 1);
    assert(!strcmp(pairs[0].name, "tone") && pairs[0].first == 0);
    assert(!strcmp(pairs[1].name, "scale") && pairs[1].first == 2);

    Record r = mixed;
    r.installed_package = "baseline";
    pairs[0] = pairs[1] = (Pair){"unused", -1};
    n = 0;
    assert(matches(check_properties(&r, pairs, 2, &n), "package mismatch") && n == 2);
    assert(!strcmp(pairs[0].name, "tone") && pairs[0].first == 0);
    assert(!strcmp(pairs[1].name, "scale") && pairs[1].first == 2);
    r = mixed;
    r.count = 2;
    assert(matches(check_properties(&r, pairs, 2, &n), "output mismatch") && n == 1);
    r = mixed;
    r.expected = (Pair[]){{"scale", 2}, {"tone", 0}};
    assert(matches(check_properties(&r, pairs, 2, &n), "output mismatch"));
    r.expected = (Pair[]){{"other", 0}, {"scale", 2}};
    assert(matches(check_properties(&r, pairs, 2, &n), "output mismatch"));

    int32_t value = INT32_MIN;
    Property list[] = {mixed.properties[0], {"empty", &value, 0},
                       {"unavailable", NULL, 1}, mixed.properties[2]};
    r = mixed;
    r.properties = list;
    r.count = 4;
    assert(!check_properties(&r, pairs, 2, &n) && n == 2);
    pairs[1].first = -1;
    assert(matches(check_properties(&r, pairs, 1, &n), "output buffer full"));
    assert(n == 1 && pairs[1].first == -1);
    assert(matches(check_properties(&r, NULL, 0, &n), "output buffer full") && n == 0);

    r.properties = NULL;
    r.expected = NULL;
    r.count = r.expected_count = 0;
    assert(!check_properties(&r, NULL, 0, &n) && n == 0);
    r.properties = (Property[]){{"signed", &value, 1}};
    r.expected = (Pair[]){{"signed", INT32_MIN}};
    r.count = r.expected_count = 1;
    assert(!check_properties(&r, pairs, 1, &n));
    value = 1;
    assert(pairs[0].first == INT32_MIN);
    assert(matches(check_properties(&r, pairs, 1, &n), "output mismatch"));
    return 0;
}
