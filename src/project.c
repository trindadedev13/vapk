#include "project.h"

#include <dirent.h>
#include <malloc.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <unistd.h>
#include <yaml.h>

#include "util.h"

#define PROJECT_CONFIG_NAME "name"
#define PROJECT_CONFIG_BUILD_PATH "build-path"
#define PROJECT_CONFIG_DEPENDENCIES "dependencies"
#define PROJECT_CONFIG_BINS "bins"
#define PROJECT_CONFIG_ANDROID "android"

#define PROJECT_CONFIG_A_SDK_PATH "sdk-path"
#define PROJECT_CONFIG_A_SDK_API_VERSION "sdk-api-version"
#define PROJECT_CONFIG_A_SDK_MIN_API_VERSION "sdk-min-api-version"

#define PROJECT_CONFIG_A_MANIFEST_PATH "manifest-path"
#define PROJECT_CONFIG_A_RES_PATH "res-path"
#define PROJECT_CONFIG_A_JAVA_PATH "java-path"

#define PROJECT_CONFIG_A_KEYSTORE_PATH "keystore-path"
#define PROJECT_CONFIG_A_KEYSTORE_ALIAS "keystore-alias"
#define PROJECT_CONFIG_A_KEYSTORE_STORE_PASS "keystore-store-pass"
#define PROJECT_CONFIG_A_KEYSTORE_KEY_PASS "keystore-key-pass"

#define PROJECT_CONFIG_B_AAPT2 "aapt2"
#define PROJECT_CONFIG_B_D8 "d8"
#define PROJECT_CONFIG_B_JAVAC "javac"
#define PROJECT_CONFIG_B_JAR "jar"
#define PROJECT_CONFIG_B_JARSIGNER "jarsigner"
#define PROJECT_CONFIG_B_ZIP "zip"
#define PROJECT_CONFIG_B_ZIPALIGN "zipalign"

enum config_ctx_t { CTX_ROOT, CTX_ANDROID, CTX_BINS, CTX_DEPS };

static char *expand(const char *x, const char *y)
{
        size_t zl = strlen(x) + strlen(y) + 2;
        char *z = malloc(zl);
        snprintf(z, zl, "%s/%s", x, y);
        return z;
}

int load_project(struct project_t *p, const char *path, bool silent_fallback)
{
        int config_fd;
        char *config_content;
        size_t config_content_len;
        enum config_ctx_t config_ctx = CTX_ROOT;
        bool expecting_key = true;
        yaml_parser_t yp;
        yaml_event_t ye;
        char ckey[100] = { 0 }, buf[128] = { 0 };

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

        yaml_parser_initialize(&yp);
        yaml_parser_set_input_string(&yp, (unsigned char *)config_content,
                                     config_content_len);

        for (;;) {
                yaml_parser_parse(&yp, &ye);

                if (ye.type == YAML_MAPPING_START_EVENT) {
                        if (strcmp(ckey, PROJECT_CONFIG_ANDROID) == 0) {
                                config_ctx = CTX_ANDROID;
                                ckey[0] = '\0';
                        } else if (strcmp(ckey, PROJECT_CONFIG_BINS) == 0) {
                                config_ctx = CTX_BINS;
                                ckey[0] = '\0';
                        }
                        expecting_key = true;
                }

                if (ye.type == YAML_SEQUENCE_START_EVENT) {
                        if (strcmp(ckey, PROJECT_CONFIG_DEPENDENCIES) == 0) {
                                config_ctx = CTX_DEPS;
                                ckey[0] = '\0';
                        }
                        expecting_key = false;
                }

                if (ye.type == YAML_SEQUENCE_END_EVENT) {
                        config_ctx = CTX_ROOT;
                        expecting_key = true;
                }

                if (ye.type == YAML_STREAM_END_EVENT) {
                        break;
                }

                if (ye.type == YAML_SCALAR_EVENT) {
                        char *value = (char *)ye.data.scalar.value;
                        if (config_ctx == CTX_DEPS) {
                                if (p->deps.count >= p->deps.capacity) {
                                        p->deps.capacity *= 2;
                                        p->deps.data = realloc(
                                                p->deps.data,
                                                sizeof(char *) *
                                                        p->deps.capacity);
                                }
                                p->deps.data[p->deps.count++] = strdup(value);
                                continue;
                        }
                        if (expecting_key) {
                                strcpy(ckey, value);
                                expecting_key = false;
                        } else {
                                expecting_key = true;
                                if (config_ctx == CTX_ROOT) {
                                        if (strcmp(ckey, PROJECT_CONFIG_NAME) ==
                                            0)
                                                p->name = strdup(value);
                                        else if (strcmp(ckey,
                                                        PROJECT_CONFIG_BUILD_PATH) ==
                                                 0)
                                                p->build_path =
                                                        expand(path, value);
                                } else if (config_ctx == CTX_ANDROID) {
                                        if (strcmp(ckey,
                                                   PROJECT_CONFIG_A_SDK_PATH) ==
                                            0)
                                                p->android.sdk_path =
                                                        strdup(value);
                                        else if (strcmp(ckey,
                                                        PROJECT_CONFIG_A_SDK_API_VERSION) ==
                                                 0)
                                                p->android.sdk_api_version =
                                                        atoi(value);
                                        else if (strcmp(ckey,
                                                        PROJECT_CONFIG_A_SDK_MIN_API_VERSION) ==
                                                 0)
                                                p->android.sdk_min_api_version =
                                                        atoi(value);
                                        else if (strcmp(ckey,
                                                        PROJECT_CONFIG_A_MANIFEST_PATH) ==
                                                 0)
                                                p->android.manifest_path =
                                                        expand(path, value);
                                        else if (strcmp(ckey,
                                                        PROJECT_CONFIG_A_RES_PATH) ==
                                                 0)
                                                p->android.res_path =
                                                        expand(path, value);
                                        else if (strcmp(ckey,
                                                        PROJECT_CONFIG_A_JAVA_PATH) ==
                                                 0)
                                                p->android.java_path =
                                                        expand(path, value);
                                        else if (strcmp(ckey,
                                                        PROJECT_CONFIG_A_KEYSTORE_PATH) ==
                                                 0)
                                                p->android.keystore_path =
                                                        expand(path, value);
                                        else if (strcmp(ckey,
                                                        PROJECT_CONFIG_A_KEYSTORE_ALIAS) ==
                                                 0)
                                                p->android.keystore_alias =
                                                        strdup(value);
                                        else if (strcmp(ckey,
                                                        PROJECT_CONFIG_A_KEYSTORE_STORE_PASS) ==
                                                 0)
                                                p->android.keystore_store_pass =
                                                        strdup(value);
                                        else if (strcmp(ckey,
                                                        PROJECT_CONFIG_A_KEYSTORE_KEY_PASS) ==
                                                 0)
                                                p->android.keystore_key_pass =
                                                        strdup(value);
                                } else if (config_ctx == CTX_BINS) {
                                        if (strcmp(ckey,
                                                   PROJECT_CONFIG_B_AAPT2) == 0)
                                                p->bins.aapt2 = strdup(value);
                                        else if (strcmp(ckey,
                                                        PROJECT_CONFIG_B_D8) ==
                                                 0)
                                                p->bins.d8 = strdup(value);
                                        else if (strcmp(ckey,
                                                        PROJECT_CONFIG_B_JAVAC) ==
                                                 0)
                                                p->bins.javac = strdup(value);
                                        else if (strcmp(ckey,
                                                        PROJECT_CONFIG_B_JAR) ==
                                                 0)
                                                p->bins.jar = strdup(value);
                                        else if (strcmp(ckey,
                                                        PROJECT_CONFIG_B_JARSIGNER) ==
                                                 0)
                                                p->bins.jarsigner =
                                                        strdup(value);
                                        else if (strcmp(ckey,
                                                        PROJECT_CONFIG_B_ZIP) ==
                                                 0)
                                                p->bins.zip = strdup(value);
                                        else if (strcmp(ckey,
                                                        PROJECT_CONFIG_B_ZIPALIGN) ==
                                                 0)
                                                p->bins.zipalign =
                                                        strdup(value);
                                }
                        }
                }
                yaml_event_delete(&ye);
        }

        yaml_parser_delete(&yp);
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

        if (!p->android.java_path) {
                puts("error: missing mandatory field in config: android:java-path");
                return -1;
        }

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
                if (!silent_fallback) puts("-- no build-path provided. falling back to ./build");
        }

        if (!p->android.sdk_path) {
                char *sdkpath = getenv("ANDROID_SDK");
                if (!sdkpath)
                        sdkpath = getenv("ANDROID_HOME");
                if (!sdkpath) {
                        puts("error: env(ANDROID_SDK) nor env(ANDROID_HOME) are defined.");
                        return -1;
                }
                if (!silent_fallback) printf("-- no android:sdk-path provided. falling back to %s\n",
                       sdkpath);
                p->android.sdk_path = strdup(sdkpath);
        }

        if (!p->bins.aapt2) {
                char *aapt2 = which("aapt2");
                if (!aapt2) {
                        puts("error: aapt2 not found using which.");
                        return -1;
                }
                if (!silent_fallback) printf("-- no bins:aapt2 provided. falling back to %s\n",
                       aapt2);
                p->bins.aapt2 = aapt2;
        }

        if (!p->bins.d8) {
                char *d8 = which("d8");
                if (!d8) {
                        puts("error: d8 not found using which.");
                        return -1;
                }
                if (!silent_fallback) printf("-- no bins:d8 provided. falling back to %s\n", d8);
                p->bins.d8 = d8;
        }

        if (!p->bins.javac) {
                char *javac = which("javac");
                if (!javac) {
                        puts("error: javac not found using which.");
                        return -1;
                }
                if (!silent_fallback) printf("-- no bins:javac provided. falling back to %s\n",
                       javac);
                p->bins.javac = javac;
        }

        if (!p->bins.jar) {
                char *jar = which("jar");
                if (!jar) {
                        puts("error: jar not found using which.");
                        return -1;
                }
                if (!silent_fallback) printf("-- no bins:jar provided. falling back to %s\n", jar);
                p->bins.jar = jar;
        }

        if (!p->bins.jarsigner) {
                char *jarsigner = which("jarsigner");
                if (!jarsigner) {
                        puts("error: jarsigner not found using which.");
                        return -1;
                }
                if (!silent_fallback) printf("-- no bins:jarsigner provided. falling back to %s\n",
                       jarsigner);
                p->bins.jarsigner = jarsigner;
        }

        if (!p->bins.zip) {
                char *zip = which("zip");
                if (!zip) {
                        puts("error: zip not found using which.");
                        return -1;
                }
                if (!silent_fallback) printf("-- no bins:zip provided. falling back to %s\n", zip);
                p->bins.zip = zip;
        }

        if (!p->bins.zipalign) {
                char *zipalign = which("zipalign");
                if (!zipalign) {
                        puts("error: zipalign not found using which.");
                        return -1;
                }
                if (!silent_fallback) printf("-- no bins:zipalign provided. falling back to %s\n",
                       zipalign);
                p->bins.zipalign = zipalign;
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
        free(p->bins.jarsigner);
        free(p->bins.zip);
        free(p->bins.zipalign);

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

        memset(cmd, 0, sizeof cmd);
        snprintf(cmd, sizeof cmd,
                 "%s link --auto-add-overlay "
                 "--manifest %s "
                 "-I %s "
                 "--min-sdk-version %d "
                 "--target-sdk-version %d "
                 "--java %s/generated/java/ "
                 "-R %s/generated/res.zip "
                 "-o %s/unaligned.apk",
                 p->bins.aapt2, p->android.manifest_path, buf,
                 p->android.sdk_min_api_version, p->android.sdk_api_version,
                 p->build_path, p->build_path, p->build_path);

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
                        jf->files[jf->len++] = '\0';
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

int make_apk(struct project_t *p)
{
        char cmd[512] = { 0 };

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
