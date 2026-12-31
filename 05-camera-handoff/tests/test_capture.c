#include "select_capture.h"
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void reject(Graph g, Frame f, const char *reason)
{
    int node = -2;
    const char *error = select_capture(g, f, &node);
    assert(error && !strcmp(error, reason) && node == -2);
}

int main(void)
{
    Graph g = example_graph();
    Frame f = example_frame();
    int node;
    assert(!select_capture(g, f, &node) && node == 41);
    Output outputs[] = {g.outputs[0], g.outputs[1]};
    g.outputs = outputs;
    outputs[0].node = 53;
    assert(!select_capture(g, f, &node) && node == 53);
    outputs[0].node = 0;
    assert(!select_capture(g, f, &node) && node == 0);
    outputs[0].node = -1;
    reject(g, f, "invalid node number");
    outputs[0].node = 41;
    outputs[1].role = "main";
    reject(g, f, "ambiguous main output");
    outputs[1].format = "RGB";
    assert(!select_capture(g, f, &node) && node == 41);
    outputs[1] = example_graph().outputs[1];
    outputs[0].format = "RGB";
    reject(g, f, "unsupported output format");

    g = example_graph();
    Link links[] = {g.links[0], g.links[1], g.links[2]};
    g.links = links;
    links[0].enabled = false;
    reject(g, f, "missing sensor link");
    links[0].enabled = true;
    links[1].enabled = false;
    reject(g, f, "missing main link");
    links[1].enabled = true;
    const Profile profiles[] = {{"overlay", "grid-day"}, {"copy", "grid-night"}};
    g.profiles = profiles;
    g.nprofiles = 2;
    reject(g, f, "expected one grid-day profile in overlay");

    g = example_graph();
    f.width = 4;
    assert(!select_capture(g, f, &node) && node == 41);
    f.width = 5;
    reject(g, f, "invalid width or stride");
    f = example_frame();
    f.stride = INT64_MAX;
    reject(g, f, "grid does not match layout");
    f = example_frame();
    f.release = "early";
    reject(g, f, "unexpected clock, range or release rule");
    f = example_frame();
    f.timestamp = -1;
    reject(g, f, "invalid timestamp");
    f = example_frame();
    int samples[] = {256, 100, 255, 0};
    Row rows[] = {{samples, 4}, f.rows[1]};
    f.rows = rows;
    reject(g, f, "invalid byte");
    samples[0] = 0;
    samples[3] = -1;
    reject(g, f, "invalid byte");
    rows[0].count = 3;
    reject(g, f, "grid does not match layout");
    puts("capture tests passed");
    return 0;
}
