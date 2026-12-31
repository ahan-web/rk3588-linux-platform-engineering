#include "select_capture.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

static bool linked(Graph graph, const char *from, const char *to)
{
    for (size_t i = 0; i < graph.nlinks; ++i) {
        Link link = graph.links[i];
        if (link.enabled && !strcmp(link.from, from) && !strcmp(link.to, to))
            return true;
    }
    return false;
}

static const char *check_frame(Frame f)
{
    if (f.id < 0) return "invalid id";
    if (f.timestamp < 0) return "invalid timestamp";
    if (f.width < 0) return "invalid width";
    if (f.height < 0) return "invalid height";
    if (f.stride < 0) return "invalid stride";
    if (strcmp(f.clock, "monotonic-us") || strcmp(f.range, "full") ||
        strcmp(f.release, "after-last-read"))
        return "unexpected clock, range or release rule";
    if (!f.width || f.width > f.stride)
        return "invalid width or stride";
    if (!f.nrows || f.nrows != (uintmax_t)f.height)
        return "grid does not match layout";
    for (size_t i = 0; i < f.nrows; ++i)
        if (f.rows[i].count != (uintmax_t)f.stride)
            return "grid does not match layout";
    for (size_t i = 0; i < f.nrows; ++i) {
        Row row = f.rows[i];
        for (size_t j = 0; j < row.count; ++j)
            if (row.samples[j] < 0 || row.samples[j] > 255)
                return "invalid byte";
    }
    return NULL;
}

const char *select_capture(Graph graph, Frame frame, int *node)
{
    if (!linked(graph, "sensor", "isp"))
        return "missing sensor link";
    bool has_main = false;
    const Output *match = NULL;
    size_t choices = 0;
    for (size_t i = 0; i < graph.noutputs; ++i) {
        const Output *output = &graph.outputs[i];
        if (strcmp(output->role, "main") || !linked(graph, "isp", output->port))
            continue;
        has_main = true;
        if (!strcmp(output->format, frame.format)) {
            ++choices;
            match = output;
        }
    }
    if (!has_main)
        return "missing main link";
    if (strcmp(frame.format, "Y8"))
        return "unsupported frame format";
    if (!match)
        return "unsupported output format";
    if (choices > 1)
        return "ambiguous main output";
    if (graph.nprofiles != 1 || strcmp(graph.profiles[0].location, "overlay") ||
        strcmp(graph.profiles[0].label, "grid-day"))
        return "expected one grid-day profile in overlay";

    if (match->node < 0)
        return "invalid node number";
    const char *error = check_frame(frame);
    if (!error)
        *node = match->node;
    return error;
}

Graph example_graph(void)
{
    static const Link links[] = {
        {"sensor", "isp", true}, {"isp", "port-a", true}, {"isp", "port-b", true}
    };
    static const Output outputs[] = {
        {"port-a", 41, "main", "Y8"}, {"port-b", 47, "preview", "Y8"}
    };
    static const Profile profile = {"overlay", "grid-day"};
    return (Graph){links, 3, outputs, 2, &profile, 1};
}

Frame example_frame(void)
{
    static const int grid[][4] = {{0, 100, 255, 0}, {255, 100, 0, 0}};
    static const Row rows[] = {{grid[0], 4}, {grid[1], 4}};
    return (Frame){7, 900, 3, 2, 4, "Y8", "monotonic-us", "full",
                   "after-last-read", rows, 2};
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "--fault")))
        return 2;
    Graph graph = example_graph();
    Frame frame = example_frame();
    Link links[] = {graph.links[0], graph.links[1], graph.links[2]};
    links[0].enabled = argc == 1;
    graph.links = links;
    int node;
    const char *error = select_capture(graph, frame, &node);
    if (error) {
        puts(error);
        return 1;
    }
    printf("main node=%d frame=%" PRId64 " release=%s\n", node, frame.id, frame.release);
    return 0;
}
#endif
