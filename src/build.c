# define MISC_BUILD
# define MISC_IMPLEMENTATIONS
# include "headers/misc.h"

# include <string.h>
# include <stdio.h>

enum BuildFlags {
    BUILD_RUN      = 1,
    BUILD_RELEASE  = 2,
    BUILD_DEBUGGER = 4,
};

void print_help() {
    puts(
        "\nFlags:\n"
        "\t-h / --help - print this message\n"
        "\t-r / --run  - run the program after compilation\n"
        "\t-g          - attach the debugger\n"
        "\t--release   - compile into release version\n"
    );
    exit(0);
}

int main(int argc, char** argv) {
    rebuild_builder_cmd(argv, cmd_new("gcc", "-Wall", "%", "-o", "%"), vec_new(char*, "src/build.c"));

    enum BuildFlags flags = 0;
    for (int i = 1;; ++i) {
        if (argv[i] == NULL) break;
        else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) print_help();
        else if (strcmp(argv[i], "-r") == 0 || strcmp(argv[i], "--run") == 0) flags |= BUILD_RUN;
        else if (strcmp(argv[i], "-g") == 0) flags |= BUILD_DEBUGGER;
        else if (strcmp(argv[i], "--release") == 0) flags |= BUILD_RELEASE;
        else print_help();
    }

    char** sources = vec_new(char*, "src/main.c", "src/init.c");
    CMD cmd = ptr_to_value(NULL);

    cmd_push(cmd, "gcc", "-Wall", "-Wextra");
    cmd_push_func(cmd, vec_count(sources), sources);
    if (flags & BUILD_RELEASE)
        cmd_push(cmd, "-O3", "-flto", "-fdata-sections", "-ffunction-sections", "-Wl,--gc-sections", "-s");
    if (flags & BUILD_DEBUGGER) cmd_push(cmd, "-ggdb");
    cmd_push(cmd, "-lvulkan", "-lm", "-o", "target");
    // TODO: link with glfw
    cmd_run(cmd);

    if (flags & BUILD_RUN) cmd_run(cmd_new("./target"));
}

