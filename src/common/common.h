#ifndef COMMON_H
#define COMMON_H

#define BASE_IMPLEMENTATION
#include "base.h"
#include "input.h"

#include "host/plateform.h"
#include "lib/cloud.h"
#include "lib/renderer.h"

typedef struct Application {
    Arena *scratch;
    Renderer renderer;
    Platform platform;
    Camera camera;
    Grid grid;
    Cloud cloud;
} Application;

#endif
