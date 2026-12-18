/* kbdprobe.suprx: can a *main plugin inside SceShell read a Bluetooth keyboard?
 *
 * Install under *main (next to psp2xmb). It changes nothing and hooks
 * nothing: from its own low-priority thread it polls
 *   - sceHidKeyboardEnumerate: is a keyboard handle there (pair, unpair,
 *     switch off and on: does it come and go?)
 *   - sceHidKeyboardPeek on that handle: the raw reports, logged only when
 *     they change (modifiers, keycodes, the unknown bytes, timestamp)
 *   - sceCtrlPeekBufferPositive: the pad buttons, logged when they change, to
 *     see whether the system already turns arrow keys into D-pad bits
 * and writes it to ux0:data/kbdprobe.log.
 *
 * Peek, not Read: Read may take the reports away from SceShell's own text
 * input. If Peek never returns a report while keys are pressed, create the
 * empty file ux0:data/kbdprobe.read and reboot: the probe then also calls the
 * blocking sceHidKeyboardRead, from a second thread of its own.
 *
 * Boot-loop guard: ux0:data/kbdprobe.boot exists from start until the probe
 * has run 60 s. If it's still there at the next start, that boot crashed: the
 * probe then stays off and only logs that. Nothing runs in the first 20 s
 * after boot.
 *
 * Report buffers: RetroArch's PSTV driver passes a plain array of reports
 * (cast to SceHidKeyboardReport **), not an array of pointers; same here.
 */
#include <psp2/kernel/modulemgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/io/fcntl.h>
#include <psp2/ctrl.h>
#include <psp2/hid.h>
#include <stdarg.h>
#include <stdint.h>

#define LOG_PATH "ux0:data/kbdprobe.log"
#define GUARD_PATH "ux0:data/kbdprobe.boot"
#define READ_FLAG "ux0:data/kbdprobe.read"

#define START_DELAY_US (20 * 1000000)
#define GUARD_CLEAR_US (60 * 1000000)
#define POLL_US 16000         /* about one frame */
#define ENUM_EVERY_US 1000000 /* look for a keyboard once a second */
#define MAX_LINES 20000

/* No C runtime in a plugin: the compiler may still emit these. */
void *memset(void *d, int c, unsigned n) {
    unsigned char *p = d;
    while (n--) *p++ = (unsigned char)c;
    return d;
}
void *memcpy(void *d, const void *s, unsigned n) {
    unsigned char *p = d;
    const unsigned char *q = s;
    while (n--) *p++ = *q++;
    return d;
}

/* ---------------- log ---------------- */

static SceUID g_lock = -1;
static char g_buf[8192];
static int g_len, g_lines;
static SceUInt64 g_t0;
static volatile int g_stop;

static void flush_locked(void) {
    if (g_len <= 0) return;
    SceUID fd = sceIoOpen(LOG_PATH, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_APPEND, 0666);
    if (fd >= 0) {
        sceIoWrite(fd, g_buf, g_len);
        sceIoClose(fd);
    }
    g_len = 0;
}

static void lg(const char *fmt, ...) {
    char line[256];
    int n = sceClibSnprintf(line, sizeof line, "%7u ms  ", (unsigned)((sceKernelGetProcessTimeWide() - g_t0) / 1000));
    va_list ap;
    va_start(ap, fmt);
    int m = sceClibVsnprintf(line + n, sizeof line - n, fmt, ap);
    va_end(ap);
    if (m <= 0) return;
    n += m;
    if (n >= (int)sizeof line) n = sizeof line - 1;
    if (g_lock >= 0) sceKernelLockMutex(g_lock, 1, NULL);
    if (g_lines < MAX_LINES) {
        if (++g_lines == MAX_LINES) n = sceClibSnprintf(line, sizeof line, "log full, nothing more this boot\n");
        if (g_len + n > (int)sizeof g_buf) flush_locked();
        sceClibMemcpy(g_buf + g_len, line, n);
        g_len += n;
    }
    if (g_lock >= 0) sceKernelUnlockMutex(g_lock, 1);
}

static void lg_flush(void) {
    if (g_lock >= 0) sceKernelLockMutex(g_lock, 1, NULL);
    flush_locked();
    if (g_lock >= 0) sceKernelUnlockMutex(g_lock, 1);
}

static int file_exists(const char *path) {
    SceUID fd = sceIoOpen(path, SCE_O_RDONLY, 0);
    if (fd < 0) return 0;
    sceIoClose(fd);
    return 1;
}

/* ---------------- reports ---------------- */

/* USB HID usage IDs, the keys psp2xmb would map; anything else stays hex */
static const char *key_name(unsigned k) {
    static char s[8];
    if (k >= 0x04 && k <= 0x1D) return s[0] = (char)('a' + k - 0x04), s[1] = 0, s;
    if (k >= 0x1E && k <= 0x26) return s[0] = (char)('1' + k - 0x1E), s[1] = 0, s;
    if (k >= 0x3A && k <= 0x45) return sceClibSnprintf(s, sizeof s, "F%u", k - 0x39), s;
    switch (k) {
    case 0x27: return "0";
    case 0x28: return "Enter";
    case 0x29: return "Esc";
    case 0x2A: return "Backspace";
    case 0x2B: return "Tab";
    case 0x2C: return "Space";
    case 0x4A: return "Home";
    case 0x4B: return "PgUp";
    case 0x4C: return "Delete";
    case 0x4D: return "End";
    case 0x4E: return "PgDn";
    case 0x4F: return "Right";
    case 0x50: return "Left";
    case 0x51: return "Down";
    case 0x52: return "Up";
    }
    sceClibSnprintf(s, sizeof s, "0x%02X", k);
    return s;
}

/* "Enter Up" etc.; mods "ctrl shift alt gui" from modifiers[0] (left|right) */
static void describe(const SceHidKeyboardReport *r, char *out, int size) {
    int n = 0;
    unsigned m = r->modifiers[0];
    static const char *const mods[4] = {"ctrl", "shift", "alt", "gui"};
    for (int i = 0; i < 4; i++)
        if (m & (0x11u << i)) n += sceClibSnprintf(out + n, size - n, "%s+", mods[i]);
    int keys = 0;
    for (int i = 0; i < 6; i++)
        if (r->keycodes[i]) n += sceClibSnprintf(out + n, size - n, "%s%s", keys++ ? " " : "", key_name(r->keycodes[i]));
    if (!keys && n) out[n - 1] = 0; /* modifiers alone: drop the trailing + */
    if (!keys && !n) sceClibSnprintf(out, size, "(none)");
}

/* the 16 bytes before the timestamp, as they are: the layout is only partly known */
static void raw_hex(const SceHidKeyboardReport *r, char *out, int size) {
    const unsigned char *b = (const unsigned char *)r;
    int n = 0;
    for (int i = 0; i < 16 && n < size - 4; i++) n += sceClibSnprintf(out + n, size - n, "%02X%s", b[i], i == 2 || i == 8 ? " | " : " ");
}

static int same_keys(const SceHidKeyboardReport *a, const SceHidKeyboardReport *b) {
    return sceClibMemcmp(a, b, 16) == 0; /* everything but the timestamp */
}

static void log_report(const char *via, int got, const SceHidKeyboardReport *r) {
    char keys[96], hex[64];
    describe(r, keys, sizeof keys);
    raw_hex(r, hex, sizeof hex);
    lg("%s: %d report(s), latest: %-24s raw %s ts %u ms\n", via, got, keys, hex, (unsigned)(r->timestamp / 1000));
}

/* ---------------- threads ---------------- */

static volatile int g_handle = -1; /* keyboard handle from Enumerate, -1 = none */

/* sceHidKeyboardRead is documented as blocking: it gets a thread of its own */
static int read_thread(SceSize args, void *argp) {
    (void)args;
    (void)argp;
    static SceHidKeyboardReport rep[SCE_HID_MAX_REPORT];
    static SceHidKeyboardReport last;
    int last_err = 0, reads = 0;
    lg("read thread: started (ux0:data/kbdprobe.read is there)\n");
    while (!g_stop) {
        int h = g_handle;
        if (h < 0) {
            sceKernelDelayThread(250000);
            continue;
        }
        int got = sceHidKeyboardRead((SceUInt32)h, (SceHidKeyboardReport **)rep, SCE_HID_MAX_REPORT);
        if (!reads++) lg("read: first call returned %d (0x%08X)\n", got, (unsigned)got);
        if (got < 0) {
            if (got != last_err) lg("read: error 0x%08X\n", (unsigned)got), last_err = got;
            sceKernelDelayThread(250000);
            continue;
        }
        last_err = 0;
        for (int i = 0; i < got && i < SCE_HID_MAX_REPORT; i++)
            if (!same_keys(&rep[i], &last)) {
                log_report("read", got, &rep[i]);
                last = rep[i];
            }
        if (got == 0) sceKernelDelayThread(POLL_US); /* it didn't block after all */
    }
    return 0;
}

static int probe_thread(SceSize args, void *argp) {
    (void)args;
    (void)argp;
    sceKernelDelayThread(START_DELAY_US);
    lg("polling: Enumerate every %u ms, Peek and the pad every %u ms\n", ENUM_EVERY_US / 1000, POLL_US / 1000);
    lg_flush();

    if (file_exists(READ_FLAG)) {
        SceUID th = sceKernelCreateThread("kbdprobe_read", read_thread, 191, 0x2000, 0, 0, NULL);
        lg("read thread: create %08X\n", (unsigned)th);
        if (th >= 0) sceKernelStartThread(th, 0, NULL);
    } else {
        lg("read thread: off (create ux0:data/kbdprobe.read to try sceHidKeyboardRead)\n");
    }

    static SceHidKeyboardReport rep[SCE_HID_MAX_REPORT];
    static SceHidKeyboardReport last;
    int last_enum = 0x7FFFFFFF, last_peek_err = 0, peeks_logged = 0, guard_cleared = 0;
    unsigned last_buttons = 0;
    SceUInt64 next_enum = 0, next_flush = 0, start = sceKernelGetProcessTimeWide();

    while (!g_stop) {
        SceUInt64 now = sceKernelGetProcessTimeWide();

        if (now >= next_enum) {
            next_enum = now + ENUM_EVERY_US;
            int handles[SCE_HID_MAX_DEVICE_COUNT];
            for (int i = 0; i < SCE_HID_MAX_DEVICE_COUNT; i++) handles[i] = -1;
            int n = sceHidKeyboardEnumerate(handles, 1); /* 1, as RetroArch */
            if (n != last_enum) {
                lg("enumerate: %d (0x%08X), handle %d\n", n, (unsigned)n, handles[0]);
                last_enum = n;
            }
            int h = n > 0 ? handles[0] : -1;
            if (h != g_handle) {
                lg("keyboard %s (handle %d)\n", h >= 0 ? "found" : "gone", h >= 0 ? h : g_handle);
                g_handle = h;
                sceClibMemset(&last, 0, sizeof last);
                peeks_logged = 0;
            }
        }

        int h = g_handle;
        if (h >= 0) {
            int got = sceHidKeyboardPeek((SceUInt32)h, (SceHidKeyboardReport **)rep, SCE_HID_MAX_REPORT);
            if (peeks_logged < 3) lg("peek: returned %d (0x%08X)\n", got, (unsigned)got), peeks_logged++;
            if (got < 0) {
                if (got != last_peek_err) lg("peek: error 0x%08X\n", (unsigned)got), last_peek_err = got;
            } else {
                last_peek_err = 0;
                /* the newest report: first or last of the buffer is not known, so log both ends when they differ */
                if (got > 0) {
                    const SceHidKeyboardReport *a = &rep[0], *z = &rep[(got < SCE_HID_MAX_REPORT ? got : SCE_HID_MAX_REPORT) - 1];
                    const SceHidKeyboardReport *newest = z->timestamp >= a->timestamp ? z : a;
                    if (!same_keys(newest, &last)) {
                        log_report("peek", got, newest);
                        last = *newest;
                    }
                }
            }
        }

        SceCtrlData pad;
        sceClibMemset(&pad, 0, sizeof pad);
        sceCtrlPeekBufferPositive(0, &pad, 1);
        if (pad.buttons != last_buttons) {
            lg("pad: buttons %08X\n", pad.buttons);
            last_buttons = pad.buttons;
        }

        if (!guard_cleared && now - start >= GUARD_CLEAR_US) {
            sceIoRemove(GUARD_PATH);
            guard_cleared = 1;
            lg("60 s without a crash: boot guard cleared\n");
        }
        if (now >= next_flush) {
            next_flush = now + 1000000;
            lg_flush();
        }
        sceKernelDelayThread(POLL_US);
    }
    lg_flush();
    return 0;
}

void _start() __attribute__((weak, alias("module_start")));

int module_start(SceSize argc, const void *args) {
    (void)argc;
    (void)args;
    g_t0 = sceKernelGetProcessTimeWide();
    {
        /* kept across boots (a crashed boot must leave its lines); an oversized one starts over */
        SceUID fd = sceIoOpen(LOG_PATH, SCE_O_RDONLY, 0);
        if (fd >= 0) {
            SceOff size = sceIoLseek(fd, 0, SCE_SEEK_END);
            sceIoClose(fd);
            if (size > 1024 * 1024) sceIoRemove(LOG_PATH);
        }
    }
    g_lock = sceKernelCreateMutex("kbdprobe_log", 0, 0, NULL);
    lg("######## kbdprobe start ########\n");

    if (file_exists(GUARD_PATH)) {
        sceIoRemove(GUARD_PATH);
        lg("previous boot did not finish: probe stays off this boot\n");
        lg_flush();
        return SCE_KERNEL_START_SUCCESS;
    }
    SceUID g = sceIoOpen(GUARD_PATH, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    if (g >= 0) sceIoClose(g);
    lg("waiting %u s before the first poll\n", START_DELAY_US / 1000000);
    lg_flush();

    SceUID th = sceKernelCreateThread("kbdprobe", probe_thread, 191, 0x2000, 0, 0, NULL);
    if (th >= 0) sceKernelStartThread(th, 0, NULL);
    return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize argc, const void *args) {
    (void)argc;
    (void)args;
    g_stop = 1;
    lg_flush();
    return SCE_KERNEL_STOP_SUCCESS;
}
