#ifndef API_H
#define API_H

#include "common.h"

typedef struct {
    void (*load)(Application *app);
    void (*unload)(Application *app);
    void (*update)(Application *app, f64 delta_time);
} LibAPI;

#endif // API_H
