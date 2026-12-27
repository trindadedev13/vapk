#ifndef dab_project
#define dab_project

#include <stddef.h>
#include <stdbool.h>

struct abi_t {
        char *name;
        char *build_command;
        char *object_path;
        char *target_path;
};

struct project_t {
        char *name;
        char *build_path;

        struct {
                char *sdk_path;
                char *manifest_path;
                char *res_path;
                char *java_path;
                char *keystore_path;

                char *keystore_alias;
                char *keystore_store_pass;
                char *keystore_key_pass;

                int sdk_api_version;
                int sdk_min_api_version;

                bool no_java; /* app só nativo: sem javac, jar, d8 e classes.dex */
        } android;

        struct {
                char **data;
                size_t count;
                size_t capacity;
        } deps;

        struct {
                char *aapt2;
                char *javac;
                char *jar;
                char *d8;
                char *zip;
                char *zipalign;
                char *jarsigner;
                char *apksigner;
        } bins;

        struct {
                bool __using;
                char *path;
                struct {
                        struct abi_t *data;
                        size_t count;
                        size_t capacity;
                } abis;
        } native;
};

int load_project(struct project_t *, const char *, bool);
void destroy_project(struct project_t *);

int build_res(struct project_t *);
int build_java(struct project_t *);
int build_dex(struct project_t *);
int build_native(struct project_t *);
int make_apk(struct project_t *);

#endif
