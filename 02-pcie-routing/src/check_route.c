#include "check_route.h"
#include <string.h>

static const char *lane_for(Tree tree, const char *phy)
{
    for (size_t i = 0; i < tree.nphys; ++i)
        if (!strcmp(tree.phys[i].name, phy))
            return tree.phys[i].lane;
    return NULL;
}

unsigned check_route(const Endpoint *devices, size_t count, Tree tree,
                     FILE *routes, FILE *errors)
{
    if (!count) {
        if (errors)
            fputs("no endpoints\n", errors);
        return NO_ENDPOINTS;
    }
    unsigned issues = 0;
    /* Keep wiring conflicts even if the controller configuration also fails. */
    for (size_t i = 0; i < count; ++i) {
        for (size_t j = i; j > 0; --j) {
            if (!strcmp(devices[j - 1].lane, devices[i].lane)) {
                issues |= SHARED;
                if (errors)
                    fprintf(errors, "%s shared by %s and %s\n", devices[i].lane,
                            devices[j - 1].device, devices[i].device);
                break;
            }
        }
    }
    for (size_t i = 0; i < tree.nports; ++i) {
        const Controller *c = &tree.ports[i];
        if (c->enabled && !lane_for(tree, c->phy)) {
            issues |= UNKNOWN_PHY;
            if (errors)
                fprintf(errors, "%s references unknown PHY %s\n", c->port, c->phy);
        }
    }
    for (size_t i = 0; i < count; ++i) {
        Endpoint d = devices[i];
        size_t paths = 0;
        const Controller *chosen = NULL;
        for (size_t j = 0; j < tree.nports; ++j) {
            const Controller *c = &tree.ports[j];
            if (!c->enabled)
                continue;
            const char *lane = lane_for(tree, c->phy);
            if (lane && !strcmp(lane, d.lane)) {
                ++paths;
                chosen = c;
            }
        }
        if (paths != 1) {
            issues |= paths ? MULTIPLE_PATHS : NO_PATH;
            if (errors)
                fprintf(errors, "%s on %s: %zu active paths\n", d.device, d.lane, paths);
        } else if (strcmp(chosen->reset, d.reset)) {
            issues |= RESET_MISMATCH;
            if (errors)
                fprintf(errors, "%s on %s: %s reset %s, expected %s\n",
                        d.device, d.lane, chosen->port, chosen->reset, d.reset);
        } else if (routes) {
            fprintf(routes, "%s -> %s -> %s -> %s (reset %s)\n",
                    d.device, d.lane, chosen->phy, chosen->port, d.reset);
        }
    }
    return issues;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "--fault")))
        return 2;
    const Endpoint wiring[] = {{"wired", "lane-2", "amber"}, {"radio", "lane-1", "teal"}};
    const Phy phys[] = {{"north", "lane-2"}, {"south", "lane-1"}};
    const Controller ports[] = {
        {"port-1", argc == 2 ? "south" : "north", "amber", true},
        {"port-2", argc == 2 ? "north" : "south", "teal", true}
    };
    return check_route(wiring, 2, (Tree){phys, 2, ports, 2}, stdout, stdout) != 0;
}
#endif
