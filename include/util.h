#ifndef dab_util
#define dab_util

#include <linux/stat.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#define pmkdir _mkdir(s)
#define prmdir _rmdir(s)
#else
#include <unistd.h>
#include <dirent.h>
#define pmkdir(s) mkdir(s, 0700)
#define prmdir(s) rmdir(s)
#endif

static __attribute__((unused)) bool fexists(const char *s)
{
        return access(s, F_OK) == 0;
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

static __attribute__((unused)) bool rrmdir(const char *s, void (*foreachfile)(const char *))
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
                               if (foreachfile) foreachfile(fph);
                        }
                }
                closedir(d);
                prmdir(s);
                return true;
        }
        return false;
}

#endif
