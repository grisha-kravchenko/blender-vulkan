// the inner header of a project
// if the project gets huge enough it might be wise to split this file,
// but for now to prevent overly complicating let's keep it simple.

# ifndef P_MAIN_HEADER
# define P_MAIN_HEADER 1

# include <vulkan/vulkan_core.h>
# include <glfw3.h>
# include <stdlib.h>

# define MISC_VECTOR
# include "misc.h"

# include <vk_mem_alloc.h>

// rust types
typedef uint32_t u32;
typedef int32_t i32;
typedef uint64_t u64;
typedef int64_t i64;
typedef uint8_t u8;
typedef int8_t i8;

typedef size_t usize;

typedef struct {
    GLFWwindow*      window;
    VkImage*         images;
    VkSemaphore*     submit_semaphores;
    VmaAllocator     allocator;
    u32              queue_family_index;
    VkInstance       instance;
    VkPhysicalDevice physical_device;
    VkDevice         device;
    VkQueue          queue;
    VkSwapchainKHR   swapchain;
    VkSurfaceKHR     surface;
    VkSemaphore      image_aviable;
    VkCommandPool    cmd_pool;
    VkCommandBuffer  cmd_buffer;
    VkFence          frame_fence;
# ifdef DEBUG
    VkDebugUtilsMessengerEXT debug_messenger;
# endif
} Program;

// FUNCTIONS
void initialise(Program* program);
void destroy_program(Program* program);

void chk_raw(VkResult result, char* file, u32 line);
# define chk(result) chk_raw(result, __FILE__, __LINE__)

# endif
