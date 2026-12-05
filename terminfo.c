/* MSVC flags getenv() as "unsafe"; we only read env vars, so silence it. */
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif

#include "terminfo.h"

/*
 * Platform support for walking the process tree to find the terminal
 * emulator binary. Each platform provides get_ppid() and get_comm();
 * platforms without them fall back to environment variables and $TERM.
 */
#if defined(__linux__)
#define HAVE_PROC_WALK 1
#include <sys/types.h>
#include <unistd.h>

static pid_t get_ppid(pid_t pid)
{
    char path[64];
    snprintf(path, sizeof(path), "/proc/%d/stat", (int)pid);

    FILE *f = fopen(path, "r");
    if (!f) return -1;

    int ppid = -1;
    if (fscanf(f, "%*d %*s %*c %d", &ppid) != 1)
        ppid = -1;
    fclose(f);
    return (pid_t)ppid;
}

static int get_comm(pid_t pid, char *buf, size_t sz)
{
    char path[64];
    snprintf(path, sizeof(path), "/proc/%d/comm", (int)pid);

    FILE *f = fopen(path, "r");
    if (!f) return -1;

    if (!fgets(buf, (int)sz, f)) {
        fclose(f);
        return -1;
    }
    buf[strcspn(buf, "\n")] = 0;
    fclose(f);
    return 0;
}

#elif defined(__APPLE__) || defined(__FreeBSD__) || defined(__OpenBSD__)
#define HAVE_PROC_WALK 1
#include <sys/param.h>
#include <sys/types.h>
#include <sys/sysctl.h>
#if defined(__FreeBSD__)
#include <sys/user.h>
#endif
#include <unistd.h>

static int get_kinfo(pid_t pid, struct kinfo_proc *kp)
{
    size_t len = sizeof(*kp);
#if defined(__OpenBSD__)
    int mib[] = { CTL_KERN, KERN_PROC, KERN_PROC_PID, (int)pid,
                  (int)sizeof(struct kinfo_proc), 1 };
#else
    int mib[] = { CTL_KERN, KERN_PROC, KERN_PROC_PID, (int)pid };
#endif

    if (sysctl(mib, sizeof(mib) / sizeof(mib[0]), kp, &len, NULL, 0) < 0 || len == 0)
        return -1;
    return 0;
}

static pid_t get_ppid(pid_t pid)
{
    struct kinfo_proc kp;
    if (get_kinfo(pid, &kp) < 0) return -1;

#if defined(__APPLE__)
    return kp.kp_eproc.e_ppid;
#elif defined(__FreeBSD__)
    return kp.ki_ppid;
#else
    return kp.p_ppid;
#endif
}

static int get_comm(pid_t pid, char *buf, size_t sz)
{
    struct kinfo_proc kp;
    if (get_kinfo(pid, &kp) < 0) return -1;

#if defined(__APPLE__)
    snprintf(buf, sz, "%s", kp.kp_proc.p_comm);
#elif defined(__FreeBSD__)
    snprintf(buf, sz, "%s", kp.ki_comm);
#else
    snprintf(buf, sz, "%s", kp.p_comm);
#endif
    return 0;
}
#endif

#ifdef HAVE_PROC_WALK
static const char *match_terminal_binary(const char *name)
{
    if (!strcmp(name, "xfce4-terminal")) return "XFCE Terminal";
    if (!strcmp(name, "gnome-terminal")) return "GNOME Terminal";
    if (!strcmp(name, "konsole")) return "Konsole";
    if (!strcmp(name, "alacritty")) return "Alacritty";
    if (!strcmp(name, "kitty")) return "kitty";
    if (!strcmp(name, "wezterm")) return "WezTerm";
    if (!strcmp(name, "foot")) return "foot";
    if (!strcmp(name, "xterm")) return "xterm";
    if (!strcmp(name, "urxvt")) return "rxvt-unicode";
    if (!strcmp(name, "Terminal")) return "Apple Terminal";
    if (!strcmp(name, "iTerm2")) return "iTerm2";
    return NULL;
}

static const char *detect_terminal_proc(void)
{
    pid_t pid = getpid();
    char name[64];

    for (int i = 0; i < 10 && pid > 1; i++) {
        if (get_comm(pid, name, sizeof(name)) == 0) {
            const char *hit = match_terminal_binary(name);
            if (hit) return hit;
        }
        pid = get_ppid(pid);
    }
    return NULL;
}
#endif

static const char *getenv_or(const char *name, const char *fallback)
{
    const char *v = getenv(name);
    return v ? v : fallback;
}

#ifndef _WIN32
static const char *detect_terminal_env(void)
{
    if (getenv("WT_SESSION")) return "Windows Terminal";
    if (getenv("KITTY_WINDOW_ID")) return "kitty";
    if (getenv("WEZTERM_EXECUTABLE")) return "WezTerm";
    if (getenv("ALACRITTY_LOG")) return "Alacritty";
    if (getenv("KONSOLE_VERSION")) return "Konsole";
    if (getenv("TERMINATOR_UUID")) return "Terminator";
    if (getenv("TILIX_ID")) return "Tilix";
    if (getenv("GNOME_TERMINAL_SCREEN")) return "GNOME Terminal";
    if (getenv("MATE_TERMINAL_SCREEN")) return "MATE Terminal";
    if (getenv("LXTERMINAL_UUID")) return "LXTerminal";
    if (getenv("VTE_VERSION") && getenv("XTERM_VERSION")) return "XFCE Terminal";
    if (getenv("VTE_VERSION")) return "VTE-based terminal";
    if (getenv("TMUX")) return "tmux";
    if (getenv("STY")) return "screen";
    /* Not detected; caller falls back to process walk / $TERM.
     * Don't print here: this runs every frame while curses owns the screen. */
    return NULL;
}
#endif

const char *detect_shell(void)
{
    if (getenv("BASH_VERSION")) return "bash";
    if (getenv("ZSH_VERSION"))  return "zsh";
    if (getenv("FISH_VERSION")) return "fish";

    return getenv_or("SHELL", "unknown");
}

#ifdef _WIN32
const char *detect_terminal(void)
{
    if (getenv("WT_SESSION")) return "Windows Terminal";
    return "Windows Console (PDCurses)";
}
#else
const char *detect_terminal(void)
{
    const char *t;

    t = detect_terminal_env();
    if (t) return t;

#ifdef HAVE_PROC_WALK
    t = detect_terminal_proc();
    if (t) return t;
#endif

    /* fallback */
    return getenv_or("TERM", "unknown");
}
#endif
