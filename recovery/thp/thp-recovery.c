#include <android/log.h>
#include <dlfcn.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

typedef int (*thp_main_fn)(void);

/* Recovery may not have logd. Expose liblog's print interface to the
 * libraries loaded by dlopen so their diagnostics reach the ADB shell. */
__attribute__((visibility("default")))
int __android_log_print(int priority, const char *tag, const char *fmt, ...)
{
    if (priority < ANDROID_LOG_INFO)
        return 0;
    va_list args;
    va_start(args, fmt);
    flockfile(stderr);
    fprintf(stderr, "[%s] ", tag ? tag : "THP");
    int n = vfprintf(stderr, fmt, args);
    fputc('\n', stderr);
    funlockfile(stderr);
    va_end(args);
    return n;
}

int main(void)
{
    if (getuid() != 0) {
        fputs("Run as root in recovery.\n", stderr);
        return 1;
    }
    if (access("/dev/xiaomi-touch", R_OK | W_OK) != 0) {
        perror("/dev/xiaomi-touch");
        return 1;
    }

    void *lib = dlopen("/tmp/vthp/libtouchreport.so", RTLD_NOW | RTLD_LOCAL);
    if (!lib) {
        fprintf(stderr, "dlopen: %s\n", dlerror());
        return 1;
    }
    dlerror();
    thp_main_fn run = (thp_main_fn)dlsym(lib, "thp_daemon_main");
    const char *err = dlerror();
    if (err || !run) {
        fprintf(stderr, "dlsym: %s\n", err ? err : "symbol unavailable");
        return 1;
    }

    fputs("Calling thp_daemon_main()\n", stderr);
    int rc = run();
    fprintf(stderr, "thp_daemon_main returned %d\n", rc);
    return rc ? 1 : 0;
}
