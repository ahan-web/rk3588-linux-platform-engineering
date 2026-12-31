#ifndef CHECK_BOOT_ORDER_H
#define CHECK_BOOT_ORDER_H

#include <stdio.h>

typedef enum { MODULE, BUILTIN, UNKNOWN_DRIVER } Driver;
typedef enum { BUILD_MODULE, ASSEMBLE, COPY, INSTALL, SEAL,
               ENUMERATE, MOUNT, PROBE, REQUEST } Event;
typedef struct { const Event *events; size_t count; } Timeline;
enum { RADIO_MODULE = 1, RADIO_FIRMWARE = 2, AUDIO_MODULE = 4 };
enum {
    LATE_BUILD = 1, NO_MODULE = 2, EARLY_PROBE = 4, BAD_DRIVER = 8,
    COPY_ONLY = 16, BUILD_ORDER = 32, NO_FIRMWARE = 64, BOOT_ORDER = 128,
    NO_MOUNT = 256, EARLY_REQUEST = 512
};

/* Each timeline borrows count events. Files describe the sealed inventory. */
unsigned check_boot(Driver driver, Timeline build, unsigned files, Timeline boot, FILE *log);

#endif
