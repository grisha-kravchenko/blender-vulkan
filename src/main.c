# include <vulkan/vulkan.h>
# include <stdio.h>

# define MISC_IMPLEMENTATIONS
# define MISC_VECTOR
# include "headers/misc.h"
# include "headers/header.h"

int main() {
    Program program = {0};
    initialise(&program);
    destroy_program(&program);
    return 0;
}

void chk_raw(VkResult result, char* file, u32 line) {
    if (result == VK_SUCCESS) return;
    fprintf(stderr, "[FATAL ERROR] Unwrapping unsuccessfull result: %i in [%s:%d]\n", result, file, line);
    abort();
}
