#include "check_boot_order.h"
#include <string.h>

/* A missing event sorts after the last real event on its own timeline. */
static size_t first(Timeline t, Event event)
{
    for (size_t i = 0; i < t.count; ++i)
        if (t.events[i] == event)
            return i;
    return t.count;
}

static unsigned issue(FILE *log, unsigned flag, const char *text)
{
    if (log)
        fprintf(log, "%s\n", text);
    return flag;
}

unsigned check_boot(Driver driver, Timeline build, unsigned files, Timeline boot, FILE *log)
{
    size_t assembly = first(build, ASSEMBLE), copy = first(build, COPY);
    size_t install = first(build, INSTALL), seal = first(build, SEAL);
    size_t mount = first(boot, MOUNT), probe = first(boot, PROBE);
    size_t request = first(boot, REQUEST);
    unsigned errors = 0;
    if (driver == MODULE) {
        if (assembly == build.count || first(build, BUILD_MODULE) >= assembly)
            errors |= issue(log, LATE_BUILD, "module must be built before assembly");
        if (!(files & RADIO_MODULE))
            errors |= issue(log, NO_MODULE, "module missing from image");
        if (probe < boot.count && mount >= probe)
            errors |= issue(log, EARLY_PROBE, "module probe requires mounted root");
    } else if (driver != BUILTIN) {
        errors |= issue(log, BAD_DRIVER, "unknown driver mode");
    }

    if (copy < build.count && install == build.count)
        errors |= issue(log, COPY_ONLY, "firmware package copied but never installed");
    else if (!(assembly < copy && copy < install && install < seal && seal < build.count))
        errors |= issue(log, BUILD_ORDER,
                        "expected assembly, package copy, installation and sealing in order");
    if (!(files & RADIO_FIRMWARE))
        errors |= issue(log, NO_FIRMWARE, "firmware missing from image");
    if (!(first(boot, ENUMERATE) < probe && probe < request && request < boot.count))
        errors |= issue(log, BOOT_ORDER, "expected enumeration, probe and request in order");
    if (mount == boot.count)
        errors |= issue(log, NO_MOUNT, "root never mounted");
    else if (request < mount)
        errors |= issue(log, EARLY_REQUEST, "firmware requested before mount");
    return errors;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "--fault")))
        return 2;
    const Event build[] = {BUILD_MODULE, ASSEMBLE, COPY, INSTALL, SEAL};
    const Event normal[] = {ENUMERATE, MOUNT, PROBE, REQUEST};
    const Event early[] = {ENUMERATE, PROBE, REQUEST, MOUNT};
    if (argc == 2)
        return check_boot(BUILTIN, (Timeline){build + 1, 4}, RADIO_FIRMWARE,
                          (Timeline){early, 4}, stdout) != 0;
    if (check_boot(MODULE, (Timeline){build, 5}, RADIO_MODULE | RADIO_FIRMWARE,
                   (Timeline){normal, 4}, stdout))
        return 1;
    puts("Image contents and first request order agree.");
    return 0;
}
#endif
