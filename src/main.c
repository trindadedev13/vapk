#include <malloc.h>
#include <stddef.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>

#include "project.h"
#include "util.h"

static int run(const char *path)
{
        int status;
        struct project_t pc = { 0 };

        if (load_project(&pc, path, false) != 0) {
                puts("error: failed to load project config.");
                return -1;
        }

        if (build_res(&pc) != 0)
                return -1;
        if (!pc.android.no_java) {
                if (build_java(&pc) != 0)
                        return -1;
                if (build_dex(&pc) != 0)
                        return -1;
        }

        status = build_native(&pc);
        if (status != 2 && status != 0) return -1;

        if (make_apk(&pc) != 0)
                return -1;

        destroy_project(&pc);
        return 0;
}

static void foreachfile(const char *s)
{
        printf("-- Deleting %s\n", s);
}

static int clean(const char *path)
{
        struct project_t p = { 0 };
        if (load_project(&p, path, true) != 0) {
                puts("error: failed to load project config.");
                return -1;
        }

        rrmdir(p.build_path, foreachfile);
        return 0;
}

int main(int argc, char **argv)
{
        const char *action;
        if (argc < 2) {
                printf("error: please provide an action, see \"%s help\".\n",
                       argv[0]);
                return -1;
        }

        action = argv[1];
        if (strcmp(action, "help") == 0) {
        } else if (strcmp(action, "run") == 0) {
                char *path;

                if (argc < 3) {
                        puts("error: you must provide a project path");
                        return -1;
                }
                path = argv[2];

                if (!path) {
                        puts("error: somehow project config file path is null");
                        return -1;
                }

                if (run(path) != 0) {
                        return -1;
                }
        } else if (strcmp(action, "clean") == 0) {
                char *path;

                if (argc < 3) {
                        puts("error: you must provifed a project path");
                        return -1;
                }
                path = argv[2];

                if (!path) {
                        puts("error: somehow project config file path is null");
                        return -1;
                }

                if (clean(path) != 0) {
                        return -1;
                }
        }

        return 0;
}
