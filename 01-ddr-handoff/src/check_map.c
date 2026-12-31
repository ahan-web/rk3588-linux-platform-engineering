#include "check_map.h"
#include <inttypes.h>
#include <string.h>

static int valid(Map map)
{
    if (!map.spans || !map.count)
        return 0;
    for (size_t i = 0; i < map.count; ++i) {
        Span s = map.spans[i];
        if (s.start < 0 || s.end <= s.start)
            return 0;
    }
    return 1;
}

/* Extend a covered prefix without sorting or changing the caller's banks. */
static int covered(Span s, Map map)
{
    int64_t cursor = s.start;
    while (cursor < s.end) {
        int64_t next = cursor;
        for (size_t i = 0; i < map.count; ++i) {
            Span bank = map.spans[i];
            if (bank.start <= cursor && bank.end > next)
                next = bank.end;
        }
        if (next == cursor)
            return 0;
        cursor = next;
    }
    return 1;
}

static unsigned require(Span s, Map map, unsigned issue, const char *what,
                        const char *why, FILE *log)
{
    if (covered(s, map))
        return 0;
    if (log)
        fprintf(log, "%s [%" PRId64 ", %" PRId64 ") %s\n", what, s.start, s.end, why);
    return issue;
}

unsigned check_map(Map declared, Map accessible, Map requests, FILE *log)
{
    if (!valid(declared) || !valid(accessible) || !valid(requests)) {
        if (log)
            fputs("missing or invalid block interval\n", log);
        return INVALID_MAP;
    }
    unsigned issues = 0;
    for (size_t i = 0; i < requests.count; ++i) {
        Span r = requests.spans[i];
        issues |= require(r, declared, OUTSIDE_DECLARED, "request",
                          "outside declared map", log);
        issues |= require(r, accessible, OUTSIDE_ACCESSIBLE, "request",
                          "outside accessible map", log);
    }
    for (size_t i = 0; i < declared.count; ++i)
        issues |= require(declared.spans[i], accessible, PHANTOM, "declared bank",
                          "includes inaccessible blocks", log);
    for (size_t i = 0; i < accessible.count; ++i)
        issues |= require(accessible.spans[i], declared, EXCLUDED, "usable bank",
                          "partly or fully excluded", log);
    return issues;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "--fault")))
        return 2;
    const Span banks[] = {{0, 8}, {12, 20}};
    const Span normal[] = {{3, 8}, {12, 15}, {19, 20}};
    const Span overrun = {19, 21};
    Map requests = argc == 2 ? (Map){&overrun, 1} : (Map){normal, 3};
    puts("writer=stream next boot=stored");
    if (check_map((Map){banks, 2}, (Map){banks, 2}, requests, stdout))
        return 1;
    puts("Maps agree and all requests fit.");
    return 0;
}
#endif
