#ifndef SELECT_CAPTURE_H
#define SELECT_CAPTURE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { const char *from, *to; bool enabled; } Link;
typedef struct { const char *port; int node; const char *role, *format; } Output;
typedef struct { const char *location, *label; } Profile;
typedef struct {
    const Link *links;
    size_t nlinks;
    const Output *outputs;
    size_t noutputs;
    const Profile *profiles;
    size_t nprofiles;
} Graph;

/* Keep samples wide until even the padding has passed the Y8 range check. */
typedef struct { const int *samples; size_t count; } Row;
typedef struct {
    int64_t id, timestamp, width, height, stride;
    const char *format, *clock, *range, *release;
    const Row *rows;
    size_t nrows;
} Frame;

/* Borrow valid arrays and strings. Only write node on success (NULL error). */
const char *select_capture(Graph graph, Frame frame, int *node);
Graph example_graph(void);
Frame example_frame(void);

#endif
