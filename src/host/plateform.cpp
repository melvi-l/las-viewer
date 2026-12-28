#include "plateform.h"
#include "common/input.h"
#include "tracy/Tracy.hpp"
#include <GLFW/glfw3.h>
#include <vulkan/vulkan_core.h>

// @plateform_vulkan
static const char **platform_get_required_instance_extensions(void *context, u32 *count) {
    (void)context;
    // Platform *platform = (Platform *)context;
    return glfwGetRequiredInstanceExtensions(count);
}

static VkResult platform_create_surface(void *context, VkInstance instance, VkSurfaceKHR *surface) {
    ZoneScopedN("plat_create_surface");
    assert(instance != NULL);
    Platform *platform = (Platform *)context;
    printf("[GLFW]::VkSurface\n");
    return glfwCreateWindowSurface(
        instance,
        platform->window,
        nullptr,
        surface);
}

static Size plat_get_framebuffer_size(void *context) {
    Platform *platform = (Platform *)context;
    return {.width = (u32)platform->framebuffer_size.width, .height = (u32)platform->framebuffer_size.height};
}

void plat_update_framebuffer_size(Platform *plat) {
    int w, h;
    glfwGetFramebufferSize(plat->window, &w, &h);
    plat->framebuffer_size.width = (u32)w;
    plat->framebuffer_size.height = (u32)h;
}

void cursor_pos_callback(GLFWwindow *window, double xpos, double ypos) {
    Platform *plat = static_cast<Platform *>(glfwGetWindowUserPointer(window));

    Input input = {.kind = KIND_MOUSEMOVE, .mouse_x = (f32)xpos, .mouse_y = (f32)ypos};
    input_push(&plat->input_ring, input);
}

void mouse_button_callback(GLFWwindow *window, int button, int action, int mods) {
    Platform *plat = static_cast<Platform *>(glfwGetWindowUserPointer(window));

    Input input = {};

    switch (action) {
    case GLFW_RELEASE:
        input.kind = KIND_PRESS;
        break;
    case GLFW_PRESS:
        input.kind = KIND_RELEASE;
        break;
    default:
        fprintf(stderr, "[INPUT]: Unknown GLFW action %i", action);
        break;
    }
    
    switch (button) {
    case GLFW_MOUSE_BUTTON_1:
        input.key = MOUSE_LEFT;
        break;
    case GLFW_MOUSE_BUTTON_2:
        input.key = MOUSE_MIDDLE;
        break;
    case GLFW_MOUSE_BUTTON_3:
        input.key = MOUSE_RIGHT;
        break;
    default:
        fprintf(stderr, "[INPUT]: Unknown GLFW key %i", button);
        break;
    }

    if (mods & GLFW_MOD_CONTROL)
        input.modifiers |= MOD_CTRL;
    if (mods & GLFW_MOD_SHIFT)
        input.modifiers |= MOD_MAJ;
    if (mods & GLFW_MOD_ALT)
        input.modifiers |= MOD_ALT;

    int unknown = mods & ~(GLFW_MOD_CONTROL | GLFW_MOD_SHIFT | GLFW_MOD_ALT);
    if (unknown) {
        fprintf(stderr, "Unknown GLFW modifiers: 0x%X\n", (unsigned int)unknown);
    }

    input_push(&plat->input_ring, input);
}

bool plat_init(Platform *plat, void *user_data) {
    assert(plat != NULL);
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        return false;
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    plat->window = glfwCreateWindow(1000, 1000, "Vulkan", NULL, NULL);
    assert(plat->window);

    plat->user_data = user_data;
    glfwSetWindowUserPointer(plat->window, plat);
    plat_update_framebuffer_size(plat);

    glfwSetCursorPosCallback(plat->window, cursor_pos_callback);
    glfwSetMouseButtonCallback(plat->window, mouse_button_callback);

    plat->api = {
        .context = plat,
        .get_required_instance_extensions = platform_get_required_instance_extensions,
        .get_framebuffer_size = plat_get_framebuffer_size,
        .create_surface = platform_create_surface,
    };

    printf("[GLFW]::Window\n");
    return true;
}

void plat_destroy(Platform *plat) {
    if (plat->window != NULL) {
        glfwDestroyWindow(plat->window);
        plat->window = NULL;
    }
    glfwTerminate();
}

bool plat_should_close(Platform *plat) {
    return glfwWindowShouldClose(plat->window);
}

// in millisecond
f64 plat_get_time() {
    return glfwGetTime() * 1000;
}

void plat_poll_events(Platform *plat) {
    glfwPollEvents();
    plat_update_framebuffer_size(plat);
}
