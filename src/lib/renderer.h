#include "common/base.h"
#include <vulkan/vulkan_core.h>

typedef struct RdQueue {
    VkQueue handle;
    u32 family_index;
    // u32 queue_index;
} RdQueue;

// presented
typedef struct RdSwapchain {
    VkSwapchainKHR handle;

    VkSurfaceFormatKHR surface_format;
    VkExtent2D extent;

    u32 image_count;
    VkImage *images;
    VkImageView *image_views;

    VkSemaphore *present_semas;
} RdSwapchain;

// drawn
//
typedef struct RdHostBuffer {
    VkBuffer handle;
    VkDeviceMemory memory;

    u64 count;
    VkDeviceSize size;

    void *mapped_memory;
} RdHostBuffer;

typedef struct RdFrameContext {
    VkCommandPool pool;
    VkCommandBuffer cmd_buffer;

    VkDescriptorSet descriptor_set;
    RdHostBuffer uniform_buffer;

    VkFence render_fence;
    VkSemaphore acquire_sema;
} RdFrameContext;

typedef struct RdPipeline {
    VkPipeline handle;
    VkPipelineLayout layout;
} RdPipeline;

typedef struct RdGridUniform {
    f32 ideal_space;
    u32 flags;
} RdGridUniform;

typedef struct RdGlobalUniform {
    m_mat4 view_proj;
    m_mat4 view_proj_inv;
    RdGridUniform grid;
} RdGlobalUniform;

typedef struct Renderer {
    bool is_init;

    Arena *arena;
    VkInstance instance;
    VkSurfaceKHR surface;

    VkPhysicalDevice physical_device;
    RdQueue graphic_queue;
    RdQueue present_queue;
    VkDevice device;

    Size framebuffer_size;
    RdSwapchain swapchain;

    u32 inflight_count;
    u32 frame_index;
    RdFrameContext *frames;

    RdGlobalUniform global_uniform;
    VkDescriptorPool descriptor_pool;
    VkDescriptorSetLayout descriptor_layout;

    RdHostBuffer point_buffer;

    VkPipelineLayout pipelines_layout;
    RdPipeline point_pipeline;
    RdPipeline grid_pipeline;
} Renderer;

bool create_buffer(VkDevice device, VkPhysicalDevice physical_device, VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkSharingMode sharing_mode, u32 queue_family_index_count, const u32 *p_queue_family_indices, VkBuffer *buffer, VkDeviceMemory *memory);
