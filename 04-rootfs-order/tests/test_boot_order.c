#include "check_boot_order.h"
#undef NDEBUG
#include <assert.h>

int main(void)
{
    const Event recipe[] = {BUILD_MODULE, ASSEMBLE, COPY, INSTALL, SEAL};
    const Event normal[] = {ENUMERATE, MOUNT, PROBE, REQUEST};
    const Event early[] = {ENUMERATE, PROBE, REQUEST, MOUNT, REQUEST};
    const Event late[] = {ASSEMBLE, BUILD_MODULE, COPY, INSTALL, SEAL};
    const Event copied[] = {BUILD_MODULE, ASSEMBLE, COPY, SEAL, INSTALL};
    const unsigned files = RADIO_MODULE | RADIO_FIRMWARE;
    Timeline build = {recipe, 5}, builtin = {recipe + 1, 4}, boot = {normal, 4};

    assert(!check_boot(MODULE, build, files, boot, NULL));
    for (size_t n = 4; n <= 5; ++n)
        assert(check_boot(BUILTIN, builtin, RADIO_FIRMWARE, (Timeline){early, n}, NULL)
               == EARLY_REQUEST);
    assert(check_boot(MODULE, (Timeline){late, 5}, RADIO_FIRMWARE,
                      (Timeline){normal, 2}, NULL) == (LATE_BUILD | NO_MODULE | BOOT_ORDER));
    assert(check_boot(MODULE, (Timeline){copied, 4}, RADIO_MODULE, boot, NULL)
           == (COPY_ONLY | NO_FIRMWARE));
    assert(check_boot(MODULE, (Timeline){copied, 5}, files, boot, NULL) == BUILD_ORDER);
    assert(check_boot(MODULE, build, AUDIO_MODULE | RADIO_FIRMWARE, boot, NULL) == NO_MODULE);
    assert(check_boot(UNKNOWN_DRIVER, build, files, boot, NULL) == BAD_DRIVER);

    const Event just_in_time[] = {ENUMERATE, PROBE, MOUNT, REQUEST};
    const Event premature[] = {ENUMERATE, MOUNT, REQUEST, PROBE, REQUEST};
    Timeline delayed = {just_in_time, 4};
    assert(!check_boot(BUILTIN, builtin, RADIO_FIRMWARE, delayed, NULL));
    assert(check_boot(MODULE, build, files, delayed, NULL) == EARLY_PROBE);
    assert(check_boot(MODULE, build, files, (Timeline){early, 3}, NULL)
           == (EARLY_PROBE | NO_MOUNT));
    assert(check_boot(MODULE, build, files, (Timeline){premature, 5}, NULL) == BOOT_ORDER);
    puts("boot order tests passed");
    return 0;
}
