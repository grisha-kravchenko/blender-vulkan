# define MISC_BUILD
# define MISC_IMPLEMENTATIONS
# include "headers/misc.h"

# include <stdio.h>
# include <dirent.h>
# include <linux/limits.h>
# include <libgen.h>
# include <unistd.h>
# include <sys/stat.h>

// constants
# define GLFW_DEP_PATH "/src/dependencies/glfw"
# define VMA_DEP_PATH "/src/dependencies/VulkanMemoryAllocator/include"
# define ARTIFACTS_FOLDER "/tmp"
# define GLFW_OPTIONS "-D_GLFW_WAYLAND", "-D_GLFW_X11", "-O3", "-fdata-sections", "-ffunction-sections", "-Wl,--gc-sections", "-s", "-lm"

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

int get_absolute_path(char* path) {
    char executable_dir[PATH_MAX]; // 3 kb for a path...
    int nbytes = readlink("/proc/self/exe", executable_dir, PATH_MAX);
    if (nbytes == -1) return 1;
    executable_dir[nbytes] = '\0';
    dirname(executable_dir);
    nbytes = strlen(executable_dir);

    if (path != NULL) strcpy(path, executable_dir);

    return nbytes;
}

int build_vma() {
    char executable_dir[get_absolute_path(NULL)];
    get_absolute_path(executable_dir);

    char obj_path[vec_cat_string(NULL, vec_new(char*, executable_dir, ARTIFACTS_FOLDER, "/vma.o"))];
    vec_cat_string(obj_path, vec_new(char*, executable_dir, ARTIFACTS_FOLDER, "/vma.o"));

    struct stat st = {0};
    if (stat(obj_path, &st) != -1) return 0; // if exists no need to compile

    char source_path[vec_cat_string(NULL, vec_new(char*, executable_dir, VMA_DEP_PATH, "/vk_mem_alloc.h"))];
    vec_cat_string(source_path, vec_new(char*, executable_dir, VMA_DEP_PATH, "/vk_mem_alloc.h"));

    CMD cmd = cmd_new("g++", "-x", "c++", "-std=c++17", "-DVMA_IMPLEMENTATION", "-O3", "-fdata-sections",
        "-ffunction-sections", "-c", source_path, "-o", obj_path);
    cmd_run(cmd);

    free(*cmd);

    return 0;
}

int build_glfw() {
    DIR* directory = NULL;
    struct dirent* file;
    struct stat st = {0};

    int nbytes = get_absolute_path(NULL);
    char executable_dir[nbytes];
    get_absolute_path(executable_dir);

    char static_lib_path[vec_cat_string(NULL, vec_new(char*, executable_dir, ARTIFACTS_FOLDER, "/libglfw.a"))];
    vec_cat_string(static_lib_path, vec_new(char*, executable_dir, ARTIFACTS_FOLDER, "/libglfw.a"));

    if (stat(static_lib_path, &st) != -1) return 0; // if exists no need to compile

    char absolute_glfw_path[nbytes + sizeof(GLFW_DEP_PATH) + 13];
    char absolute_artifacts_folder[nbytes + sizeof(ARTIFACTS_FOLDER)];
    char absolute_artifacts_glfw_folder[nbytes + sizeof(ARTIFACTS_FOLDER) + sizeof("/glfw") - 1];

    vec_cat_string(absolute_glfw_path, vec_new(char*, executable_dir, GLFW_DEP_PATH, "/deps/wayland")); // reassigned later
    vec_cat_string(absolute_artifacts_folder, vec_new(char*, executable_dir, ARTIFACTS_FOLDER));
    vec_cat_string(absolute_artifacts_glfw_folder, vec_new(char*, executable_dir, ARTIFACTS_FOLDER, "/glfw"));

    if (stat(absolute_artifacts_folder, &st) == -1)
        if (mkdir(absolute_artifacts_folder, 0700) != 0) return 1;
    if (stat(absolute_artifacts_glfw_folder, &st) == -1)
        if (mkdir(absolute_artifacts_glfw_folder, 0700) != 0) return 1;

    CMD cmd = ptr_to_value(NULL);

    if ((directory = opendir(absolute_glfw_path)) == NULL) return 1;
    while ((file = readdir(directory))) {
        if (!strcmp(file->d_name, ".")) continue;
        if (!strcmp(file->d_name, "..")) continue;

        unsigned long name_length = strlen(file->d_name);
        if (strcmp(file->d_name + name_length - 4, ".xml")) continue;

        char src_xml[vec_cat_string(NULL, vec_new(char*, absolute_glfw_path, "/", file->d_name))];
        vec_cat_string(src_xml, vec_new(char*, absolute_glfw_path, "/", file->d_name));
        file->d_name[name_length - 4] = '\0'; // truncate .xml

        char output_h[vec_cat_string(NULL, vec_new(char*, absolute_artifacts_glfw_folder, "/", file->d_name, "-client-protocol.h"))];
        vec_cat_string(output_h, vec_new(char*, absolute_artifacts_glfw_folder, "/", file->d_name, "-client-protocol.h"));
        char output_c[vec_cat_string(NULL, vec_new(char*, absolute_artifacts_glfw_folder, "/", file->d_name, "-client-protocol-code.h"))];
        vec_cat_string(output_c, vec_new(char*, absolute_artifacts_glfw_folder, "/", file->d_name, "-client-protocol-code.h"));

        cmd_push(cmd, "wayland-scanner", "client-header", src_xml, output_h);
        if (cmd_run(cmd) != 0) { errno = 5; return 1; }

        cmd_push(cmd, "wayland-scanner", "private-code", src_xml, output_c);
        if (cmd_run(cmd) != 0) { errno = 5; return 1; }
    }
    closedir(directory);

    char xdg_header_flag[vec_cat_string(NULL, vec_new(char*, "-I", absolute_artifacts_glfw_folder))];
    vec_cat_string(xdg_header_flag, vec_new(char*, "-I", absolute_artifacts_glfw_folder));

    vec_cat_string(absolute_glfw_path, vec_new(char*, executable_dir, GLFW_DEP_PATH, "/src"));

    char** objects = NULL;

    if ((directory = opendir(absolute_glfw_path)) == NULL) return 1;
    while ((file = readdir(directory))) {
        if (!strcmp(file->d_name, ".")) continue;
        if (!strcmp(file->d_name, "..")) continue;

        unsigned long name_length = strlen(file->d_name);
        if (strcmp(file->d_name + name_length - 2, ".c")) continue;

        char obj_dest[strlen(absolute_artifacts_glfw_folder) + strlen(file->d_name) + 4];
        vec_cat_string(obj_dest, vec_new(char*, absolute_artifacts_glfw_folder, "/", file->d_name, ".o"));

        char obj_src[strlen(absolute_glfw_path) + strlen(file->d_name) + 2];
        vec_cat_string(obj_src, vec_new(char*, absolute_glfw_path, "/", file->d_name));

        cmd_push(cmd, "gcc", GLFW_OPTIONS, xdg_header_flag, "-c", obj_src, "-o", obj_dest);
        if (cmd_run(cmd) != 0) { errno = 5; return 1; }

        vec_push(objects, malloc(strlen(obj_dest) + 1));
        strcpy(objects[vec_count(objects) - 1], obj_dest);
    }
    closedir(directory);

    cmd_push(cmd, "gcc-ar", "rcs", static_lib_path);
    cmd_push_func(cmd, vec_count(objects), objects);
    cmd_run(cmd);

    for (int i = 0; i < vec_count(objects); ++i) free(objects[i]);
    vec_destroy(objects);

    free(*cmd); // magic library fs
    return 0;
}

int main(int argc, char** argv) {
    rebuild_builder_cmd(argv, cmd_new("gcc", "-g", "-Wall", "%", "-o", "%"), vec_new(char*, "src/build.c"));

    enum BuildFlags flags = 0;
    for (int i = 1;; ++i) {
        if (argv[i] == NULL) break;
        else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) print_help();
        else if (strcmp(argv[i], "-r") == 0 || strcmp(argv[i], "--run") == 0) flags |= BUILD_RUN;
        else if (strcmp(argv[i], "-g") == 0) flags |= BUILD_DEBUGGER;
        else if (strcmp(argv[i], "--release") == 0) flags |= BUILD_RELEASE;
        else print_help();
    }

    char executable_dir[get_absolute_path(NULL)];
    get_absolute_path(executable_dir);

    char** sources = vec_new(char*, "/src/main.c", "/src/init.c", "/tmp/vma.o");
    for (int i = 0; i < vec_count(sources); ++i) {
        char* new_str = malloc(vec_cat_string(NULL, vec_new(char*, executable_dir, sources[i])));
        vec_cat_string(new_str, vec_new(char*, executable_dir, sources[i]));
        sources[i] = new_str;
    }
    CMD cmd = ptr_to_value(NULL);

    int res = build_glfw();
    if (res) { perror("error building glfw"); return res; }
    res = build_vma();
    if (res) { perror("error building vulkan memory allocator"); return res; }

    cmd_push(cmd, "gcc", "-Wall", "-Wextra");
    cmd_push_func(cmd, vec_count(sources), sources);
    if (flags & BUILD_RELEASE)
        cmd_push(cmd, "-O3", "-flto", "-fdata-sections", "-ffunction-sections", "-Wl,--gc-sections", "-s");
    else cmd_push(cmd, "-DDEBUG", "-g");
    if (flags & BUILD_DEBUGGER) cmd_push(cmd, "-ggdb");

    char artifacts_flag[vec_cat_string(NULL, vec_new(char*, "-L", executable_dir, ARTIFACTS_FOLDER))];
    vec_cat_string(artifacts_flag, vec_new(char*, "-L", executable_dir, ARTIFACTS_FOLDER));
    char glfw_headers[vec_cat_string(NULL, vec_new(char*, "-I", executable_dir, "/src/dependencies/glfw/include/GLFW"))];
    vec_cat_string(glfw_headers, vec_new(char*, "-I", executable_dir, "/src/dependencies/glfw/include/GLFW"));
    char vma_headers[vec_cat_string(NULL, vec_new(char*, "-I", executable_dir, "/src/dependencies/VulkanMemoryAllocator/include"))];
    vec_cat_string(vma_headers, vec_new(char*, "-I", executable_dir, "/src/dependencies/VulkanMemoryAllocator/include"));

    cmd_push(cmd, "-Wl,-Bstatic", artifacts_flag, vma_headers, glfw_headers, "-lglfw", "-Wl,-Bdynamic", "-lm", "-lvulkan", "-lstdc++", "-o", "target");
    printf("----------------------------------------\n");
    cmd_run(cmd);
    printf("----------------------------------------\n");
    for (int i = 0; i < vec_count(sources); ++i) free(sources[i]);
    free(*cmd);

    if (flags & BUILD_RUN) cmd_run(cmd_new("./target"));
}

