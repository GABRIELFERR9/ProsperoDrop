#include "platform.h"
#include "log.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>

#ifdef __PROSPERO__
#include <dlfcn.h>
#include <ps5/kernel.h>
#include <sys/sysctl.h>
#endif

const char *platform_target(void)
{
    return "PS5";
}

const char *platform_state_dir(void)
{
    return "/data/questdrop";
}

void platform_firmware(char *out, size_t n)
{
#ifdef __PROSPERO__
    uint32_t fw = kernel_get_fw_version();
    snprintf(out, n, "%x.%02x", (fw >> 24) & 0xFF, (fw >> 16) & 0xFF);
#else
    if (n) out[0] = 0;
#endif
}

/* A process's name, as the PS5 kernel lays out kinfo_proc (the offsets BlueBird uses). Returns 1 if read. */
int platform_process_name(pid_t pid, char *out, size_t n)
{
#ifdef __PROSPERO__
    static unsigned char buf[4096];
    int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PID, (int)pid };
    size_t sz = sizeof(buf);
    if (sysctl(mib, 4, buf, &sz, NULL, 0) != 0 || sz < 447 + 20) return 0;
    snprintf(out, n, "%.19s", (const char *)buf + 447);
    return out[0] != 0;
#else
    (void)pid;
    (void)out;
    (void)n;
    return 0;
#endif
}

/* The rights OmniPad and BlueBird run with: the tile is registered through sceAppInstUtil, and
 * USB drives are written to */
void platform_elevate_rights(void)
{
#ifdef __PROSPERO__
    uint32_t fw = kernel_get_fw_version();
    uint8_t caps[16];
    memset(caps, 0xff, sizeof(caps));
    int a = kernel_set_ucred_authid(-1, 0x4800000000010003ULL);
    int c = kernel_set_ucred_caps(-1, caps);
    log_line("main: firmware %x.%02x, pid %d, rights raised (authid %s, caps %s)", (fw >> 24) & 0xFF, (fw >> 16) & 0xFF,
             (int)getpid(), a == 0 ? "ok" : "refused", c == 0 ? "ok" : "refused");
#endif
}

/* While there is work, the console is told that it is in use: it would go to rest mode by itself in
 * the middle of a long download */
void platform_keep_awake(void)
{
#ifdef __PROSPERO__
    static int (*tick)(void), (*reset)(void);
    static int looked, said;
    if (!looked) {
        looked = 1;
        tick = (int (*)(void))dlsym(RTLD_DEFAULT, "sceSystemServicePowerTick");
        reset = (int (*)(void))dlsym(RTLD_DEFAULT, "sceShellCoreUtilResetAutoPowerDownTimer");
    }
    int a = tick ? tick() : -1, b = reset ? reset() : -1;
    if (!said) {
        said = 1;
        log_line("main: keeping the console awake (power tick %s 0x%08x, timer reset %s 0x%08x)", tick ? "found" : "missing",
                 (unsigned)a, reset ? "found" : "missing", (unsigned)b);
    }
#endif
}
