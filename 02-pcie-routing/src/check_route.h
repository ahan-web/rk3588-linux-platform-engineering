#ifndef CHECK_ROUTE_H
#define CHECK_ROUTE_H

#include <stdbool.h>
#include <stdio.h>

typedef struct { const char *device, *lane, *reset; } Endpoint;
typedef struct { const char *name, *lane; } Phy;
typedef struct { const char *port, *phy, *reset; bool enabled; } Controller;
typedef struct {
    const Phy *phys;
    size_t nphys;
    const Controller *ports;
    size_t nports;
} Tree;

enum {
    NO_ENDPOINTS = 1, SHARED = 2, UNKNOWN_PHY = 4,
    NO_PATH = 8, MULTIPLE_PATHS = 16, RESET_MISMATCH = 32
};

/* Borrow valid arrays and strings. Either output stream may be NULL. */
unsigned check_route(const Endpoint *devices, size_t count, Tree tree,
                     FILE *routes, FILE *errors);

#endif
