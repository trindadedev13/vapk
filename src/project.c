#include "project.h"

#include <alloca.h>
#include <dirent.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <yaml.h>

#include "util.h"

#define PROJECT_CONFIG_NAME "name"
#define PROJECT_CONFIG_BUILD_PATH "build-path"
#define PROJECT_CONFIG_DEPENDENCIES "dependencies"
#define PROJECT_CONFIG_BINS "bins"
#define PROJECT_CONFIG_ANDROID "android"
#define PROJECT_CONFIG_NATIVE "native"

#define PROJECT_CONFIG_A_SDK_PATH "sdk-path"
#define PROJECT_CONFIG_A_SDK_API_VERSION "sdk-api-version"
#define PROJECT_CONFIG_A_SDK_MIN_API_VERSION "sdk-min-api-version"

#define PROJECT_CONFIG_A_MANIFEST_PATH "manifest-path"
#define PROJECT_CONFIG_A_RES_PATH "res-path"
#define PROJECT_CONFIG_A_JAVA_PATH "java-path"
#define PROJECT_CONFIG_A_NO_JAVA "no-java"

#define PROJECT_CONFIG_A_KEYSTORE_PATH "keystore-path"
#define PROJECT_CONFIG_A_KEYSTORE_ALIAS "keystore-alias"
#define PROJECT_CONFIG_A_KEYSTORE_STORE_PASS "keystore-store-pass"
#define PROJECT_CONFIG_A_KEYSTORE_KEY_PASS "keystore-key-pass"

#define PROJECT_CONFIG_B_AAPT2 "aapt2"
#define PROJECT_CONFIG_B_D8 "d8"
#define PROJECT_CONFIG_B_JAVAC "javac"
#define PROJECT_CONFIG_B_JAR "jar"
#define PROJECT_CONFIG_B_APKSIGNER "apksigner"
#define PROJECT_CONFIG_B_JARSIGNER "jarsigner"
#define PROJECT_CONFIG_B_ZIP "zip"
#define PROJECT_CONFIG_B_ZIPALIGN "zipalign"

#define PROJECT_CONFIG_N_PATH "path"
#define PROJECT_CONFIG_N_ABI_BUILD_COMMAND "build-command"
#define PROJECT_CONFIG_N_ABI_OBJECT_PATH "object-path"
#define PROJECT_CONFIG_N_ABI_TARGET_PATH "target-path"

#define USES_NATIVE(p) ((p)->native.__using)

enum config_ctx_t {
        CTX_ROOT,
        CTX_ANDROID,
        CTX_BINS,
        CTX_DEPS,
        CTX_NATIVE,
        CTX_NATIVE_ABIS,
        CTX_NATIVE_ABI_ITEM
};

static char *expand(const char *x, const char *y)
{
        size_t zl = strlen(x) + strlen(y) + 2;
        char *z = malloc(zl);
        snprintf(z, zl, "%s/%s", x, y);
        return z;
}

#define add_null_abi(p, name) add_abi(p, name, NULL, NULL, NULL)

static struct abi_t *add_abi(struct project_t *p, const char *name,
                             const char *build_command, const char *object_path,
                             const char *target_path)
{
        struct abi_t abi = { 0 };
        abi.name = strdup(name);
        if (build_command)
                abi.build_command = strdup(build_command);
        if (object_path)
                abi.object_path = strdup(object_path);
        if (target_path)
                abi.target_path = strdup(target_path);
        appenda(&p->native.abis, abi);
        return &p->native.abis.data[p->native.abis.count - 1];
}

/** sorry.... i... vibecoded all this shit below about parsing yaml,
  * cause i have now time, i've school tomorrow 
  */

static void parse_android_node(struct project_t *p, const char *path,
                               yaml_document_t *doc, yaml_node_t *node)
{
        yaml_node_pair_t *pair;

        for (pair = node->data.mapping.pairs.start;
             pair < node->data.mapping.pairs.top; pair++) {
                yaml_node_t *key_node = yaml_document_get_node(doc, pair->key);
                yaml_node_t *value_node =
                        yaml_document_get_node(doc, pair->value);

                if (key_node->type == YAML_SCALAR_NODE &&
                    value_node->type == YAML_SCALAR_NODE) {
                        const char *key =
                                (const char *)key_node->data.scalar.value;
                        const char *value =
                                (const char *)value_node->data.scalar.value;

                        if (strcmp(key, PROJECT_CONFIG_A_NO_JAVA) == 0)
                                p->android.no_java =
                                        strcmp(value, "true") == 0;
                        else if (strcmp(key, PROJECT_CONFIG_A_SDK_PATH) == 0)
                                p->android.sdk_path = strdup(value);
                        else if (strcmp(key,
                                        PROJECT_CONFIG_A_SDK_API_VERSION) == 0)
                                p->android.sdk_api_version = atoi(value);
                        else if (strcmp(key,
                                        PROJECT_CONFIG_A_SDK_MIN_API_VERSION) ==
                                 0)
                                p->android.sdk_min_api_version = atoi(value);
                        else if (strcmp(key, PROJECT_CONFIG_A_MANIFEST_PATH) ==
                                 0)
                                p->android.manifest_path = expand(path, value);
                        else if (strcmp(key, PROJECT_CONFIG_A_RES_PATH) == 0)
                                p->android.res_path = expand(path, value);
                        else if (strcmp(key, PROJECT_CONFIG_A_JAVA_PATH) == 0)
                                p->android.java_path = expand(path, value);
                        else if (strcmp(key, PROJECT_CONFIG_A_KEYSTORE_PATH) ==
                                 0)
                                p->android.keystore_path = expand(path, value);
                        else if (strcmp(key, PROJECT_CONFIG_A_KEYSTORE_ALIAS) ==
                                 0)
                                p->android.keystore_alias = strdup(value);
                        else if (strcmp(key,
                                        PROJECT_CONFIG_A_KEYSTORE_STORE_PASS) ==
                                 0)
                                p->android.keystore_store_pass = strdup(value);
                        else if (strcmp(key,
                                        PROJECT_CONFIG_A_KEYSTORE_KEY_PASS) ==
                                 0)
                                p->android.keystore_key_pass = strdup(value);
                }
        }
}

static void parse_bins_node(struct project_t *p, yaml_document_t *doc,
                            yaml_node_t *node)
{
        yaml_node_pair_t *pair;

        for (pair = node->data.mapping.pairs.start;
             pair < node->data.mapping.pairs.top; pair++) {
                yaml_node_t *key_node = yaml_document_get_node(doc, pair->key);
                yaml_node_t *value_node =
                        yaml_document_get_node(doc, pair->value);

                if (key_node->type == YAML_SCALAR_NODE &&
                    value_node->type == YAML_SCALAR_NODE) {
                        const char *key =
                                (const char *)key_node->data.scalar.value;
                        const char *value =
                                (const char *)value_node->data.scalar.value;

                        if (strcmp(key, PROJECT_CONFIG_B_AAPT2) == 0)
                                p->bins.aapt2 = strdup(value);
                        else if (strcmp(key, PROJECT_CONFIG_B_D8) == 0)
                                p->bins.d8 = strdup(value);
                        else if (strcmp(key, PROJECT_CONFIG_B_JAVAC) == 0)
                                p->bins.javac = strdup(value);
                        else if (strcmp(key, PROJECT_CONFIG_B_JAR) == 0)
                                p->bins.jar = strdup(value);
                        else if (strcmp(key, PROJECT_CONFIG_B_APKSIGNER) == 0)
                                p->bins.apksigner = strdup(value);
                        else if (strcmp(key, PROJECT_CONFIG_B_JARSIGNER) == 0)
                                p->bins.jarsigner = strdup(value);
                        else if (strcmp(key, PROJECT_CONFIG_B_ZIP) == 0)
                                p->bins.zip = strdup(value);
                        else if (strcmp(key, PROJECT_CONFIG_B_ZIPALIGN) == 0)
                                p->bins.zipalign = strdup(value);
                }
        }
}

static void parse_abi_item_node(struct abi_t *abi, yaml_document_t *doc,
                                yaml_node_t *node)
{
        yaml_node_pair_t *pair;

        for (pair = node->data.mapping.pairs.start;
             pair < node->data.mapping.pairs.top; pair++) {
                yaml_node_t *key_node = yaml_document_get_node(doc, pair->key);
                yaml_node_t *value_node =
                        yaml_document_get_node(doc, pair->value);

                if (key_node->type == YAML_SCALAR_NODE &&
                    value_node->type == YAML_SCALAR_NODE) {
                        const char *key =
                                (const char *)key_node->data.scalar.value;
                        const char *value =
                                (const char *)value_node->data.scalar.value;

                        if (strcmp(key, "build-command") == 0)
                                abi->build_command = strdup(value);
                        else if (strcmp(key, "object-path") == 0)
                                abi->object_path = strdup(value);
                        else if (strcmp(key, "target-path") == 0)
                                abi->target_path = strdup(value);
                }
        }
}

static void parse_abis_node(struct project_t *p, yaml_document_t *doc,
                            yaml_node_t *node)
{
        yaml_node_pair_t *pair;

        for (pair = node->data.mapping.pairs.start;
             pair < node->data.mapping.pairs.top; pair++) {
                yaml_node_t *key_node = yaml_document_get_node(doc, pair->key);
                yaml_node_t *value_node =
                        yaml_document_get_node(doc, pair->value);

                if (key_node->type == YAML_SCALAR_NODE) {
                        const char *abi_name =
                                (const char *)key_node->data.scalar.value;
                        struct abi_t *abi = add_null_abi(p, abi_name);

                        if (abi && value_node->type == YAML_MAPPING_NODE) {
                                parse_abi_item_node(abi, doc, value_node);
                        }
                }
        }
}

static void parse_native_node(struct project_t *p, const char *path,
                              yaml_document_t *doc, yaml_node_t *node)
{
        yaml_node_pair_t *pair;

        p->native.__using = true;

        for (pair = node->data.mapping.pairs.start;
             pair < node->data.mapping.pairs.top; pair++) {
                yaml_node_t *key_node = yaml_document_get_node(doc, pair->key);
                yaml_node_t *value_node =
                        yaml_document_get_node(doc, pair->value);

                if (key_node->type == YAML_SCALAR_NODE) {
                        const char *key =
                                (const char *)key_node->data.scalar.value;

                        if (strcmp(key, PROJECT_CONFIG_N_PATH) == 0 &&
                            value_node->type == YAML_SCALAR_NODE) {
                                p->native.path = expand(
                                        path, (const char *)value_node->data
                                                      .scalar.value);
                        } else if (strcmp(key, "abis") == 0 &&
                                   value_node->type == YAML_MAPPING_NODE) {
                                parse_abis_node(p, doc, value_node);
                        }
                }
        }
}

static void parse_dependencies_node(struct project_t *p, yaml_document_t *doc,
                                    yaml_node_t *node)
{
        yaml_node_item_t *item;

        for (item = node->data.sequence.items.start;
             item < node->data.sequence.items.top; item++) {
                yaml_node_t *item_node = yaml_document_get_node(doc, *item);

                if (item_node && item_node->type == YAML_SCALAR_NODE) {
                        const char *dep =
                                (const char *)item_node->data.scalar.value;
                        appenda(&p->deps, strdup(dep));
                }
        }
}

static int parse_config_yaml(struct project_t *p, const char *path,
                             const char *config_content,
                             size_t config_content_len)
{
        yaml_parser_t yp;
        yaml_document_t doc;
        yaml_node_t *node;
        yaml_node_pair_t *pair;

        yaml_parser_initialize(&yp);
        yaml_parser_set_input_string(&yp, (unsigned char *)config_content,
                                     config_content_len);

        if (!yaml_parser_load(&yp, &doc)) {
                yaml_parser_delete(&yp);
                return -1;
        }

        node = yaml_document_get_root_node(&doc);
        if (!node || node->type != YAML_MAPPING_NODE) {
                yaml_document_delete(&doc);
                yaml_parser_delete(&yp);
                return -1;
        }

        for (pair = node->data.mapping.pairs.start;
             pair < node->data.mapping.pairs.top; pair++) {
                yaml_node_t *key_node = yaml_document_get_node(&doc, pair->key);
                yaml_node_t *value_node =
                        yaml_document_get_node(&doc, pair->value);

                if (key_node->type == YAML_SCALAR_NODE) {
                        const char *key =
                                (const char *)key_node->data.scalar.value;

                        if (strcmp(key, PROJECT_CONFIG_NAME) == 0 &&
                            value_node->type == YAML_SCALAR_NODE) {
                                p->name = strdup((const char *)value_node->data
                                                         .scalar.value);
                        } else if (strcmp(key, PROJECT_CONFIG_BUILD_PATH) ==
                                           0 &&
                                   value_node->type == YAML_SCALAR_NODE) {
                                p->build_path = expand(
                                        path, (const char *)value_node->data
                                                      .scalar.value);
                        } else if (strcmp(key, PROJECT_CONFIG_ANDROID) == 0 &&
                                   value_node->type == YAML_MAPPING_NODE) {
                                parse_android_node(p, path, &doc, value_node);
                        } else if (strcmp(key, PROJECT_CONFIG_BINS) == 0 &&
                                   value_node->type == YAML_MAPPING_NODE) {
                                parse_bins_node(p, &doc, value_node);
                        } else if (strcmp(key, PROJECT_CONFIG_NATIVE) == 0 &&
                                   value_node->type == YAML_MAPPING_NODE) {
                                parse_native_node(p, path, &doc, value_node);
                        } else if (strcmp(key, PROJECT_CONFIG_DEPENDENCIES) ==
                                           0 &&
                                   value_node->type == YAML_SEQUENCE_NODE) {
                                parse_dependencies_node(p, &doc, value_node);
                        }
                }
        }

        yaml_document_delete(&doc);
        yaml_parser_delete(&yp);
        return 0;
}

/* sem classes.dex o Android recusa instalar se o manifest não disser isso */
static void check_has_code(const char *manifest_path)
{
        char line[1024];
        FILE *f = fopen(manifest_path, "r");

        if (!f)
                return; /* o aapt2 já reporta esse erro */

        while (fgets(line, sizeof line, f) != NULL) {
                if (strstr(line, "android:hasCode=\"false\"")) {
                        fclose(f);
                        return;
                }
        }

        fclose(f);
        printf("warning: no-java is on, but %s doesn't set android:hasCode=\"false\" in <application>.\n",
               manifest_path);
}

WARNING_TODO("Rewrite the read file logic to use libc FILE")
int load_project(struct project_t *p, const char *path, bool silent_fallback)
{
        int config_fd;
        char *config_content;
        size_t config_content_len;
        char buf[128];

        snprintf(buf, sizeof buf, "%s/project.yml", path);
        if (!fexists(buf)) {
                memset(buf, 0, sizeof buf);
                snprintf(buf, sizeof buf, "%s/project.yaml", path);
        }
        if (!fexists(buf)) {
                printf("error: no config found at %s. you must provide it in a project.yaml or project.yml.\n",
                       path);
                return -1;
        }

        config_fd = open(buf, O_RDONLY);
        if (config_fd < 0) {
                snprintf(buf, sizeof buf, "error: failed to open your %s",
                         path);
                perror(buf);
                return -1;
        }

        config_content_len = lseek(config_fd, 0, SEEK_END);
        if (config_content_len < 0) {
                memset(buf, 0, sizeof buf);
                snprintf(buf, sizeof buf,
                         "error: failed to get size of your %s", path);
                perror(buf);
                close(config_fd);
                return -1;
        }
        lseek(config_fd, 0, SEEK_SET);

        config_content = malloc(config_content_len + 1);
        if (!config_content ||
            read(config_fd, config_content, config_content_len) < 0) {
                memset(buf, 0, sizeof buf);
                snprintf(buf, sizeof buf,
                         "error: failed to read config of your %s", path);
                perror(buf);
                free(config_content);
                close(config_fd);
                return -1;
        }
        config_content[config_content_len] = '\0';
        close(config_fd);

        p->deps.capacity = 1;
        p->deps.count = 0;
        p->deps.data = malloc(sizeof(char *) * p->deps.capacity);

        p->native.abis.capacity = 1;
        p->native.abis.count = 0;
        p->native.abis.data =
                malloc(sizeof(struct abi_t) * p->native.abis.capacity);

        parse_config_yaml(p, path, config_content, config_content_len);
        free(config_content);

        if (!p->name) {
                puts("error: missing mandatory field in config: name");
                return -1;
        }

        if (p->android.sdk_api_version == 0) {
                puts("error: missing mandatory field in config: android:sdk-api-version");
                return -1;
        }

        if (p->android.sdk_min_api_version == 0) {
                puts("error: missing mandatory field in config: android:sdk-min-api-version");
                return -1;
        }

        if (!p->android.manifest_path) {
                puts("error: missing mandatory field in config: android:manifest-path");
                return -1;
        }

        if (!p->android.res_path) {
                puts("error: missing mandatory field in config: android:res-path");
                return -1;
        }

        if (!p->android.no_java && !p->android.java_path) {
                puts("error: missing mandatory field in config: android:java-path");
                return -1;
        }

        if (p->android.no_java && !silent_fallback)
                check_has_code(p->android.manifest_path);

        if (!p->android.keystore_path) {
                puts("error: missing mandatory field in config: android:keystore-path");
                return -1;
        }

        if (!p->android.keystore_alias) {
                puts("error: missing mandatory field in config: android:keystore-alias");
                return -1;
        }

        if (!p->android.keystore_key_pass) {
                puts("error: missing mandatory field in config: android:keystore-key-pass");
                return -1;
        }

        if (!p->android.keystore_store_pass) {
                puts("error: missing mandatory field in config: android:keystore-store-pass");
                return -1;
        }

        if (!p->build_path) {
                p->build_path = strdup("./build");
                if (!silent_fallback)
                        puts("-- no build-path provided. falling back to ./build");
        }

        if (!p->android.sdk_path) {
                char *sdkpath = getenv("ANDROID_SDK");
                if (!sdkpath)
                        sdkpath = getenv("ANDROID_HOME");
                if (!sdkpath) {
                        puts("error: env(ANDROID_SDK) nor env(ANDROID_HOME) are defined.");
                        return -1;
                }
                if (!silent_fallback)
                        printf("-- no android:sdk-path provided. falling back to %s\n",
                               sdkpath);
                p->android.sdk_path = strdup(sdkpath);
        }

        if (!p->bins.aapt2) {
                char *aapt2 = which("aapt2");
                if (!aapt2) {
                        puts("error: aapt2 not found using which.");
                        return -1;
                }
                if (!silent_fallback)
                        printf("-- no bins:aapt2 provided. falling back to %s\n",
                               aapt2);
                p->bins.aapt2 = aapt2;
        }

        if (!p->android.no_java && !p->bins.d8) {
                char *d8 = which("d8");
                if (!d8) {
                        puts("error: d8 not found using which.");
                        return -1;
                }
                if (!silent_fallback)
                        printf("-- no bins:d8 provided. falling back to %s\n",
                               d8);
                p->bins.d8 = d8;
        }

        if (!p->android.no_java && !p->bins.javac) {
                char *javac = which("javac");
                if (!javac) {
                        puts("error: javac not found using which.");
                        return -1;
                }
                if (!silent_fallback)
                        printf("-- no bins:javac provided. falling back to %s\n",
                               javac);
                p->bins.javac = javac;
        }

        if (!p->android.no_java && !p->bins.jar) {
                char *jar = which("jar");
                if (!jar) {
                        puts("error: jar not found using which.");
                        return -1;
                }
                if (!silent_fallback)
                        printf("-- no bins:jar provided. falling back to %s\n",
                               jar);
                p->bins.jar = jar;
        }

        if (!p->bins.apksigner) {
                char *apksigner = which("apksigner");
                if (apksigner) {
                        if (!silent_fallback)
                                printf("-- no bins:apksigner provided. falling back to %s\n",
                                       apksigner);
                        p->bins.apksigner = apksigner;
                }
        }

        if (!p->bins.jarsigner) {
                char *jarsigner = which("jarsigner");
                if (!jarsigner) {
                        if (!p->bins.apksigner) {
                                puts("error: neither apksigner nor jarsigner found using which.");
                                return -1;
                        }
                } else {
                        if (!silent_fallback)
                                printf("-- no bins:jarsigner provided. falling back to %s\n",
                                       jarsigner);
                        p->bins.jarsigner = jarsigner;
                }
        }

        if (!p->bins.zip) {
                char *zip = which("zip");
                if (!zip) {
                        puts("error: zip not found using which.");
                        return -1;
                }
                if (!silent_fallback)
                        printf("-- no bins:zip provided. falling back to %s\n",
                               zip);
                p->bins.zip = zip;
        }

        if (!p->bins.zipalign) {
                char *zipalign = which("zipalign");
                if (!zipalign) {
                        puts("error: zipalign not found using which.");
                        return -1;
                }
                if (!silent_fallback)
                        printf("-- no bins:zipalign provided. falling back to %s\n",
                               zipalign);
                p->bins.zipalign = zipalign;
        }

        if (USES_NATIVE(p)) {
                size_t i;

                if (!p->native.path) {
                        puts("error: when using native, you must provide a native:path");
                        return -1;
                }

                if (p->native.abis.count <= 0) {
                        puts("error: when using native, you must provide at least one abi to build.");
                        return -1;
                }

                for (i = 0; i < p->native.abis.count; ++i) {
                        char *op, *tp;
                        struct abi_t *abi = &p->native.abis.data[i];

                        op = alloca(strlen(abi->object_path) + 1);
                        strcpy(op, abi->object_path);
                        free(abi->object_path);
                        abi->object_path = expand(p->native.path, op);

                        tp = alloca(strlen(abi->target_path) + 1);
                        strcpy(tp, abi->target_path);
                        free(abi->target_path);
                        abi->target_path = expand(p->build_path, tp);
                }
        }

        return 0;
}

void destroy_project(struct project_t *p)
{
        size_t i;
        free(p->name);
        free(p->build_path);

        free(p->android.sdk_path);
        free(p->android.manifest_path);
        free(p->android.res_path);
        free(p->android.java_path);
        free(p->android.keystore_path);
        free(p->android.keystore_alias);
        free(p->android.keystore_key_pass);
        free(p->android.keystore_store_pass);

        free(p->bins.aapt2);
        free(p->bins.d8);
        free(p->bins.javac);
        free(p->bins.jar);
        free(p->bins.apksigner);
        free(p->bins.jarsigner);
        free(p->bins.zip);
        free(p->bins.zipalign);

        free(p->native.path);

        for (i = 0; i < p->native.abis.count; ++i) {
                struct abi_t *abi = &p->native.abis.data[i];
                free(abi->name);
                free(abi->build_command);
                free(abi->object_path);
                free(abi->target_path);
        }

        for (i = 0; i < p->deps.count; ++i) {
                free(p->deps.data[i]);
        }
        free(p->deps.data);
}

static void mkdirs(struct project_t *p)
{
        char buf[256];
        makedir(p->build_path);
        snprintf(buf, sizeof buf, "%s/generated", p->build_path);
        makedir(buf);
}

int build_res(struct project_t *p)
{
        char cmd[512] = { 0 };
        char buf[256] = { 0 };
        char java_out[300] = { 0 };

        mkdirs(p);

        snprintf(cmd, sizeof cmd, "%s compile --dir %s -o %s/generated/res.zip",
                 p->bins.aapt2, p->android.res_path, p->build_path);

        printf("-- Compiling resources with %s\n", p->bins.aapt2);
        if (system(cmd) != 0) {
                puts("error: failed to run aapt2 compile.");
                return -1;
        }

        snprintf(buf, sizeof buf, "%s/platforms/android-%d/android.jar",
                 p->android.sdk_path, p->android.sdk_api_version);
        if (!fexists(buf)) {
                printf("error: android.jar doesn't exists at %s\n", buf);
                return -1;
        }

        /* R.java só faz sentido quando existe código Java */
        if (!p->android.no_java)
                snprintf(java_out, sizeof java_out, "--java %s/generated/java/ ",
                         p->build_path);

        memset(cmd, 0, sizeof cmd);
        snprintf(cmd, sizeof cmd,
                 "%s link --auto-add-overlay "
                 "--manifest %s "
                 "-I %s "
                 "--min-sdk-version %d "
                 "--target-sdk-version %d "
                 "%s"
                 "-R %s/generated/res.zip "
                 "-o %s/unaligned.apk",
                 p->bins.aapt2, p->android.manifest_path, buf,
                 p->android.sdk_min_api_version, p->android.sdk_api_version,
                 java_out, p->build_path, p->build_path);

        printf("-- Linking resources with %s\n", p->bins.aapt2);
        if (system(cmd) != 0) {
                puts("error: failed to run aapt2 link.");
                return -1;
        }
        return 0;
}

struct java_files_t {
        size_t capacity;
        size_t len;
        char *files;
};

int get_java_files(struct java_files_t *jf, const char *d)
{
        struct DIR *dir = opendir(d);
        struct dirent *entry = NULL;

        if (!dir) {
                perror("error: can't open dir");
                return -1;
        }

        if (jf->capacity == 0)
                jf->capacity = 32;
        if (!jf->files) {
                jf->files = malloc(jf->capacity);
                if (!jf->files) {
                        perror("error: can't allocate memory for java_files");
                        return -1;
                }
                jf->files[0] = '\0';
                jf->len = 0;
        }

        while ((entry = readdir(dir)) != NULL) {
                char fph[512];
                if (strcmp(entry->d_name, ".") == 0 ||
                    strcmp(entry->d_name, "..") == 0)
                        continue;

                snprintf(fph, sizeof fph, "%s/%s", d, entry->d_name);

                if (entry->d_type == DT_REG) {
                        size_t n = jf->len + strlen(fph) + 2;
                        size_t len = strlen(fph);
                        const char *ext = strrchr(entry->d_name, '.');
                        if (!ext || strcmp(ext, ".java") != 0) continue;
                        if (n > jf->capacity) {
                                char *r;
                                jf->capacity = n * 2;
                                r = realloc(jf->files, jf->capacity);
                                if (!r) {
                                        perror("error: can't reallocate memory for java_files");
                                        free(jf->files);
                                        return -1;
                                }
                                jf->files = r;
                        }

                        memcpy(jf->files + jf->len, fph, len);
                        jf->len += len;
                        jf->files[jf->len++] = ' ';
                        jf->files[jf->len] = '\0';
                } else if (entry->d_type == DT_DIR) {
                        get_java_files(jf, fph);
                }
        }
        closedir(dir);
        return 0;
}

int build_java(struct project_t *p)
{
        char outdir[512] = { 0 };
        char buf[512] = { 0 };
        char androidjar[512] = { 0 };
        char *cmd = NULL;
        size_t len = 0;
        struct java_files_t javafiles = { 0 };

        mkdirs(p);

        snprintf(outdir, sizeof outdir, "%s/generated/java/", p->build_path);
        makedir(outdir);

        snprintf(androidjar, sizeof androidjar,
                 "%s/platforms/android-%d/android.jar", p->android.sdk_path,
                 p->android.sdk_api_version);
        if (!fexists(androidjar)) {
                printf("error: android.jar doesn't exists at %s\n", buf);
                return -1;
        }

        snprintf(buf, sizeof buf,
                 "%s -source 8 "
                 "-target 8 "
                 "-nowarn "
                 "-proc:none "
                 "-classpath %s "
                 "-d %s ",
                 p->bins.javac, androidjar, outdir);

        len = strlen(buf);

        if (get_java_files(&javafiles, p->android.java_path) != 0) {
                printf("error: can't get java files at %s\n",
                       p->android.java_path);
                return -1;
        }

        len += javafiles.capacity;
        cmd = malloc(sizeof(char) * len);
        if (!cmd) {
                perror("error: failed to allocate javac cmd");
                free(javafiles.files);
                return -1;
        }

        strcpy(cmd, buf);
        strcat(cmd, javafiles.files);

        printf("-- Compiling java files with %s\n", p->bins.javac);
        if (system(cmd) != 0) {
                puts("error: failed to run javac compile.");
                free(javafiles.files);
                return -1;
        }
        free(javafiles.files);
        free(cmd);

        snprintf(buf, sizeof buf,
                 "jar cf %s/generated/java/classes.jar -C %s .", p->build_path,
                 outdir);
        if (system(buf) != 0) {
                puts("error: failed to run jar cmd.");
                return -1;
        }
        return 0;
}

int build_dex(struct project_t *p)
{
        char cmd[256] = { 0 };

        mkdirs(p);

        snprintf(
                cmd, sizeof cmd,
                "d8 --min-api %d --output %s/generated %s/generated/java/classes.jar",
                p->android.sdk_min_api_version, p->build_path, p->build_path);
        printf("-- Dexing %s/generated/java/classes.jar with %s\n",
               p->build_path, p->bins.d8);
        if (system(cmd) != 0) {
                puts("error: failed to run d8.");
                return -1;
        }
        return 0;
}

int build_native(struct project_t *p)

{
        size_t i = 0;
        char ocwd[512] = { 0 };

        if (!USES_NATIVE(p))
                return 2;

        getcwd(ocwd, sizeof ocwd);
        chdir(p->native.path);

        for (i = 0; i < p->native.abis.count; ++i) {
                char buf[512] = { 0 };
                char cmd[512] = { 0 };

                struct abi_t *abi = &p->native.abis.data[i];
                if (!abi) {
                        printf("error: invalid ABI at %zu\n", i);
                        return -1;
                }

                printf("-- Building Native ABI %s\n", abi->name);

                snprintf(cmd, sizeof cmd, "%s", abi->build_command);
                printf("-- Building native code with %s\n", abi->build_command);
                if (exec(cmd, buf, sizeof buf) != 0) {
                        printf("error: failed to build native code with: %s\n",
                               abi->build_command);
                        return -1;
                }
        }

        chdir(ocwd);
        return 0;
}

static int sign_with_apksigner(struct project_t *p)
{
        char cmd[1024] = { 0 };

        /* apksigner requires the apk to be aligned BEFORE signing */
        snprintf(cmd, sizeof cmd, "%s -f 4 %s/unaligned.apk %s/aligned.apk",
                 p->bins.zipalign, p->build_path, p->build_path);
        printf("-- Aligning %s/unaligned.apk with %s\n", p->build_path,
               p->bins.zipalign);
        if (system(cmd) != 0) {
                puts("error: failed to align apk with zipalign.");
                return -1;
        }

        snprintf(cmd, sizeof cmd,
                 "%s sign "
                 "--ks %s "
                 "--ks-key-alias %s "
                 "--ks-pass pass:%s "
                 "--key-pass pass:%s "
                 "--v1-signing-enabled true "
                 "--v2-signing-enabled true "
                 "--v3-signing-enabled true "
                 "--min-sdk-version %d "
                 "--out %s/signed.apk "
                 "%s/aligned.apk > /dev/null",
                 p->bins.apksigner, p->android.keystore_path,
                 p->android.keystore_alias, p->android.keystore_store_pass,
                 p->android.keystore_key_pass,
                 p->android.sdk_min_api_version, p->build_path,
                 p->build_path);

        printf("-- Signing %s/aligned.apk with %s\n", p->build_path,
               p->bins.apksigner);
        if (system(cmd) != 0) {
                puts("error: failed to sign apk with apksigner.");
                return -1;
        }

        return 0;
}

int make_apk(struct project_t *p)
{
        char cmd[512] = { 0 };

        if (!p->android.no_java) {
                snprintf(
                        cmd, sizeof cmd,
                        "%s -j -ur %s/unaligned.apk %s/generated/classes.dex > /dev/null",
                        p->bins.zip, p->build_path, p->build_path);
                printf("-- Adding %s/generated/classes.dex into %s/unaligned.apk with %s\n",
                       p->build_path, p->build_path, p->bins.zip);
                if (system(cmd) != 0) {
                        puts("error: failed to add classes.dex into unaligned.apk with zip.");
                        return -1;
                }
        }

        if (USES_NATIVE(p)) {
                size_t i = 0;
                char owd[512];

                for (; i < p->native.abis.count; ++i) {
                        char *target_dir;

                        struct abi_t *abi = &p->native.abis.data[i];
                        if (!abi) {
                                printf("error: invalid ABI at %zu\n", i);
                                break;
                        }

                        target_dir = dname(abi->target_path);
                        mkdir_p(target_dir);

                        printf("-- Copying %s -> %s\n", abi->object_path,
                               abi->target_path);

                        if (copy(abi->object_path, abi->target_path) != 0) {
                                printf("error: failed to copy %s to %s\n",
                                       abi->object_path, abi->target_path);
                                free(target_dir);
                                return -1;
                        }
                        free(target_dir);
                }

                if (!getcwd(owd, sizeof owd) || chdir(p->build_path) != 0) {
                        perror("error: failed to enter build path");
                        return -1;
                }

                /** only add the declared targets path */
                for (i = 0; i < p->native.abis.count; ++i) {
                        struct abi_t *abi = &p->native.abis.data[i];
                        const char *entry = abi->target_path;
                        size_t len = strlen(p->build_path);
                        
                        /** bins.zip relative, need to point to original dir */
                        bool rel = p->bins.zip[0] != '/' &&
                                   strchr(p->bins.zip, '/') != NULL;
                        int n;

                        /** path in the apk = target - build path */
                        if (strncmp(entry, p->build_path, len) == 0)
                                entry += len;
                        while (*entry == '/')
                                ++entry;

                        n = snprintf(cmd, sizeof cmd,
                                         "'%s%s%s' -u unaligned.apk '%s' > /dev/null",
                                         rel ? owd : "", rel ? "/" : "",
                                         p->bins.zip, entry);

                        printf("-- Adding %s into %s/unaligned.apk with %s\n",
                               entry, p->build_path, p->bins.zip);
                        if (n < 0 || (size_t)n >= sizeof cmd || system(cmd) != 0) {
                                printf("error: failed to add %s in the APK\n",
                                       entry);
                                chdir(owd);
                                return -1;
                        }
                }
                chdir(owd);
        }

        if (p->bins.apksigner) {
                if (sign_with_apksigner(p) == 0) {
                        printf("-- Build Successfull!\n");
                        return 0;
                }
                if (!p->bins.jarsigner) {
                        puts("error: apksigner failed and no jarsigner available for fallback.");
                        return -1;
                }
                puts("-- apksigner failed. falling back to jarsigner (v1 only)");
        }

        snprintf(cmd, sizeof cmd,
                 "jarsigner "
                 "-keystore %s "
                 "-storepass %s "
                 "-keypass %s "
                 "-signedjar %s/signed-unaligned.apk "
                 "%s/unaligned.apk "
                 "%s > /dev/null",
                 p->android.keystore_path, p->android.keystore_store_pass,
                 p->android.keystore_key_pass, p->build_path, p->build_path,
                 p->android.keystore_alias);

        printf("-- Signing %s/unaligned.apk with %s\n", p->build_path,
               p->bins.jarsigner);
        if (system(cmd) != 0) {
                puts("error: failed to sign apk with jarsigner.");
                return -1;
        }

        snprintf(cmd, sizeof cmd,
                 "zipalign -f 4 %s/signed-unaligned.apk %s/signed.apk",
                 p->build_path, p->build_path);
        printf("-- Aligning %s/unaligned.apk with %s\n", p->build_path,
               p->bins.zipalign);
        if (system(cmd) != 0) {
                puts("error: failed to align apk with zipalign.");
                return -1;
        }

        printf("-- Build Successfull!\n");
        return 0;
}
