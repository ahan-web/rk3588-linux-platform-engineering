#include "check_route.h"
#undef NDEBUG
#include <assert.h>
#include <string.h>

int main(void)
{
    Endpoint wiring[] = {{"wired", "lane-2", "amber"}, {"radio", "lane-1", "teal"}};
    const Phy phys[] = {{"north", "lane-2"}, {"south", "lane-1"}};
    Controller ports[] = {
        {"port-1", "north", "amber", true}, {"port-2", "south", "teal", true},
        {"other", "north", "amber", true}
    };
    Tree tree = {phys, 2, ports, 2};
    FILE *out = tmpfile();
    assert(out);
    assert(!check_route(wiring, 2, tree, out, NULL));
    rewind(out);
    char line[96];
    assert(fgets(line, sizeof line, out) &&
           !strcmp(line, "wired -> lane-2 -> north -> port-1 (reset amber)\n"));
    assert(fgets(line, sizeof line, out) &&
           !strcmp(line, "radio -> lane-1 -> south -> port-2 (reset teal)\n"));
    fclose(out);

    ports[0].phy = "south";
    ports[1].phy = "north";
    assert(check_route(wiring, 2, tree, NULL, NULL) == RESET_MISMATCH);
    ports[0].phy = "north";
    ports[1].phy = "south";
    wiring[1].lane = "lane-2";
    assert(check_route(wiring, 2, tree, NULL, NULL) == (SHARED | RESET_MISMATCH));
    wiring[1].lane = "lane-1";
    ports[0].enabled = false;
    assert(check_route(wiring, 2, tree, NULL, NULL) == NO_PATH);
    ports[0].enabled = true;
    tree.nports = 3;
    assert(check_route(wiring, 2, tree, NULL, NULL) == MULTIPLE_PATHS);
    tree.nports = 2;
    tree.phys = phys + 1;
    tree.nphys = 1;
    assert(check_route(wiring, 2, tree, NULL, NULL) == (UNKNOWN_PHY | NO_PATH));
    assert(check_route(NULL, 0, tree, NULL, NULL) == NO_ENDPOINTS);
    puts("route tests passed");
    return 0;
}
