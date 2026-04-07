#ifndef dab_util
#define dab_util

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <libgen.h>

#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/sendfile.h>

#ifdef _WIN32
#include <direct.h>
#define pmkdir _mkdir(s)
#define prmdir _rmdir(s)
#else
#include <unistd.h>
#include <dirent.h>
#define MODE 0700
#define pmkdir(s) mkdir(s, MODE)
#define prmdir(s) rmdir(s)
#endif

#define DO_PRAGMA(x) _Pragma(#x)
#define WARNING_TODO(msg) DO_PRAGMA(GCC warning "TODO: " msg)

#define TODO(message)                                                    \
        do {                                                             \
                fprintf(stderr, "%s:%d: TODO: %s\n", __FILE__, __LINE__, \
                        message);                                        \
                abort();                                                 \
        } while (0)

#define appenda(d, n)                                                          \
        do {                                                                   \
                if ((d)->count >= (d)->capacity) {                             \
                        (d)->capacity *= 2;                                    \
                        (d)->data = realloc((d)->data, sizeof(*(d)->data) *    \
                                                               (d)->capacity); \
                }                                                              \
                (d)->data[(d)->count++] = n;                                   \
        } while (0);

static __attribute__((unused)) bool fexists(const char *s)
{
        return access(s, F_OK) == 0;
}

static __attribute__((unused)) int exec(const char *cmd, char *buf,
                                        size_t buf_size)
{
        FILE *f;
        int st;

        f = popen(cmd, "r");
        if (!f)
                return -1;

        do {
        } while (fgets(buf, buf_size, f) != NULL);

        st = pclose(f);
        if (WIFEXITED(st)) {
                int exit_code = WEXITSTATUS(st);
                return exit_code;
        }

        return -2;
}

static __attribute__((unused)) char *which(const char *cmd)
{
        FILE *f;
        char buf[256];
        snprintf(buf, sizeof buf, "which %s", cmd);

        f = popen(buf, "r");
        if (!f) {
                return NULL;
        }

        memset(buf, 0, sizeof buf);
        if (fgets(buf, sizeof buf, f) != NULL) {
                char *p = strdup(buf);
                p[strcspn(p, "\n")] = 0;
                return p;
        }
        pclose(f);
        return NULL;
}

static __attribute__((unused)) bool makedir(const char *s)
{
        if (!fexists(s)) {
                pmkdir(s);
                return true;
        }
        return false;
}

static __attribute__((unused)) bool isdir(const char *s)
{
        struct stat st;
        if (stat(s, &st) != 0) {
                return false;
        } else if (S_ISDIR(st.st_mode)) {
                return true;
        }
        return false;
}

static __attribute__((unused)) bool isdirempty(const char *s)
{
        struct DIR *d = opendir(s);
        struct dirent *e = NULL;
        while ((e = readdir(d)) != NULL) {
                if (strcmp(e->d_name, ".") != 0 ||
                    strcmp(e->d_name, "..") != 0) {
                        closedir(d);
                        return false;
                }
        }
        closedir(d);
        return true;
}

static __attribute__((unused)) bool rrmdir(const char *s,
                                           void (*foreachfile)(const char *))
{
        if (isdir(s)) {
                struct DIR *d = NULL;
                struct dirent *e = NULL;

                d = opendir(s);
                while ((e = readdir(d)) != NULL) {
                        char fph[512];
                        if (strcmp(e->d_name, ".") == 0 ||
                            strcmp(e->d_name, "..") == 0)
                                continue;
                        snprintf(fph, sizeof fph, "%s/%s", s, e->d_name);

                        if (isdir(fph)) {
                                rrmdir(fph, foreachfile);
                        } else {
                                remove(fph);
                                if (foreachfile)
                                        foreachfile(fph);
                        }
                }
                closedir(d);
                prmdir(s);
                return true;
        }
        return false;
}

static __attribute__((unused)) char *dname(const char *path)
{
#ifdef __ANDROID__
        /** Android Bionic is goat and doesn't modify our path var */
        return strdup(dirname(path));
#else
        /** otherwise, other libc implementations do. */
        char *copy = strdup(path);
        dirname(copy);
        return copy;
#endif
}

static __attribute__((unused)) int mkdir_p(const char *s)
{
        char tmp[256], *p = NULL;
        size_t len = 0;

        snprintf(tmp, sizeof tmp, "%s", s);
        len = strlen(tmp);

        if (tmp[len - 1] == '/')
                tmp[len - 1] = 0;

        for (p = tmp + 1; *p; p++) {
                if (*p == '/') {
                        *p = 0;
                        makedir(tmp);
                        *p = '/';
                }
        }
        return makedir(tmp);
}

#define RCHUCK 4096

static __attribute__((unused)) int copy(const char *src, const char *dst)
{
        FILE *fsrc, *fdst;
        char buf[RCHUCK];
        size_t r;

        fsrc = fopen(src, "r+");
        if (!fsrc) {
                perror("error: failed to open src");
                return -1;
        }

        fdst = fopen(dst, "w+");
        if (!fdst) {
                perror("error: failed to open dst");
                fclose(fsrc);
                return -1;
        }

        while ((r = fread(buf, 1, sizeof buf, fsrc)) > 0) {
                if (fwrite(buf, 1, r, fdst) != r) {
                        perror("error: write");
                        fclose(fsrc);
                        fclose(fdst);
                        return -1;
                }
        }

        fclose(fsrc);
        fclose(fdst);

        memset(buf, 0, sizeof buf);

        return 0;
}

#endif
