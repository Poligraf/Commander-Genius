// Pandory DX additions to Commander Genius.
#include "pandory.h"

#include <SDL_mixer.h>

#ifdef CG_TEST
#include <base/CInput.h>
#include <widgets/GsMenuController.h>
#include <string>
#endif

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <ucontext.h>

#ifndef PANDORY_VERSION
#define PANDORY_VERSION "dev"
#endif

namespace pdx {

// ---------------------------------------------------------------- crash note (write(2) only)

static void say(const char *s) { if (write(2, s, strlen(s)) < 0) {} }

static void sayHex(const char *label, unsigned long v)
{
    char buf[11] = "0x00000000";
    for (int i = 9; i >= 2; --i, v >>= 4) buf[i] = "0123456789abcdef"[v & 15];
    say(label); say(buf); say("\n");
}

static void sayFile(const char *path)
{
    const int fd = open(path, O_RDONLY);
    if (fd < 0) return;
    char buf[512];
    ssize_t n;
    say("--- "); say(path); say("\n");
    while ((n = read(fd, buf, sizeof buf)) > 0)
        if (write(2, buf, n) < 0) break;
    close(fd);
}

static void crash(int sig, siginfo_t *info, void *context)
{
    sayHex("\n=== crash: signal ", sig);
    sayHex("fault address ", (unsigned long)info->si_addr);
#ifdef __arm__
    const ucontext_t *u = (const ucontext_t *)context;
    sayHex("pc ", u->uc_mcontext.arm_pc);
    sayHex("lr ", u->uc_mcontext.arm_lr);
    sayHex("sp ", u->uc_mcontext.arm_sp);
    sayHex("r0 ", u->uc_mcontext.arm_r0);
    sayHex("r1 ", u->uc_mcontext.arm_r1);
    sayHex("r2 ", u->uc_mcontext.arm_r2);
    sayHex("r3 ", u->uc_mcontext.arm_r3);
#else
    (void)context;
#endif
    sayFile("/proc/self/maps");
    sayFile("/proc/self/status");
    sayFile("/proc/meminfo");
    raise(sig);
}

static void installCrashNote()
{
    const char *off = getenv("CG_NO_CRASH_NOTE");
    if (off && !strcmp(off, "1")) return;
    static char stack[65536];
    stack_t ss;
    memset(&ss, 0, sizeof ss);
    ss.ss_sp = stack;
    ss.ss_size = sizeof stack;
    sigaltstack(&ss, NULL);
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = crash;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESETHAND;
    const int signals[] = {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT};
    for (int s : signals) sigaction(s, &sa, NULL);
}

static bool s_profile = false;

void startup()
{
    setvbuf(stdout, NULL, _IOLBF, 0);   // the game's own messages: in order, and kept after a crash
    installCrashNote();
    const char *p = getenv("CG_PROFILE");
    s_profile = p && !strcmp(p, "1");
    const char *scale = getenv("CG_SCALE");
    fprintf(stderr, "Commander Genius for Pandory DX, %s\n", PANDORY_VERSION);
    fprintf(stderr, "frame skip: built in (logic at a fixed rate, pictures as time allows)\n");
    fprintf(stderr, "profile: %s\n", s_profile ? "on" : "off (set CG_PROFILE=1 in the launcher)");
    fprintf(stderr, "scale: %s\n", scale ? scale : "from the game's Display menu (CG_SCALE=integer|fit|stretch)");
}

void logRenderer(SDL_Renderer *renderer)
{
    SDL_RendererInfo info;
    if (SDL_GetRendererInfo(renderer, &info) == 0)
        fprintf(stderr, "Renderer: %s%s, SDL video driver %s\n", info.name,
                (info.flags & SDL_RENDERER_ACCELERATED) ? " (accelerated)" : " (software)",
                SDL_GetCurrentVideoDriver());
}

void logDisplay(const Placement &p, int outW, int outH, int gameW, int gameH)
{
    static char last[128];
    char line[128];
    if (p.factor)
        snprintf(line, sizeof line, "display: %dx%d, game %dx%d, integer %dx (%dx%d)",
                 outW, outH, gameW, gameH, p.factor, p.w, p.h);
    else
        snprintf(line, sizeof line, "display: %dx%d, game %dx%d, %s (%dx%d)",
                 outW, outH, gameW, gameH, p.mode, p.w, p.h);
    if (strcmp(line, last))
    {
        strcpy(last, line);
        fprintf(stderr, "%s\n", line);
    }
}

// ---------------------------------------------------------------- sound device

int openAudio(int freq, Uint16 format, int channels, int chunk, int allowed)
{
    int result = -1;
    for (int attempt = 0; attempt < 8 && result != 0; ++attempt)
    {
        if (attempt == 5) unsetenv("AUDIODEV");   // never set it to an empty string
        result = Mix_OpenAudioDevice(freq, format, channels, chunk, NULL, allowed);
        if (result == 0) break;
        const char *dev = getenv("AUDIODEV");
        fprintf(stderr, "audio: open failed (AUDIODEV=%s): %s\n", dev ? dev : "(unset)", Mix_GetError());
        SDL_Delay(300);
    }
    if (result != 0)
    {
        fprintf(stderr, "audio: no sound device, running without sound\n");
        return -1;
    }
    int rate = 0, ch = 0;
    Uint16 fmt = 0;
    Mix_QuerySpec(&rate, &fmt, &ch);
    const char *dev = getenv("AUDIODEV");
    fprintf(stderr, "audio: opened, %d Hz, %d channel(s), format 0x%04x, %d frames, driver %s, AUDIODEV=%s\n",
            rate, ch, fmt, chunk, SDL_GetCurrentAudioDriver(), dev ? dev : "(unset)");
    return 0;
}

// ---------------------------------------------------------------- profile

static long residentKb()
{
    FILE *f = fopen("/proc/self/status", "r");
    if (!f) return 0;
    char line[128];
    long kb = 0;
    while (fgets(line, sizeof line, f))
        if (!strncmp(line, "VmRSS:", 6)) { kb = atol(line + 6); break; }
    fclose(f);
    return kb;
}

void profile(int ticks, float logicMs, float drawMs, float waitMs)
{
    if (!s_profile) return;
    static int frames = 0, sumTicks = 0;
    static float logic = 0, draw = 0, wait = 0, worst = 0;
    static Uint32 since = 0;
    if (logicMs + drawMs > 100.0f)   // a level load or a pause: restart the window
    {
        frames = sumTicks = 0;
        logic = draw = wait = worst = 0;
        since = 0;
        return;
    }
    if (!since) since = SDL_GetTicks();
    ++frames;
    sumTicks += ticks;
    logic += logicMs;
    draw += drawMs;
    wait += waitMs;
    if (logicMs + drawMs > worst) worst = logicMs + drawMs;
    if (frames < 120) return;
    const Uint32 span = SDL_GetTicks() - since;
    fprintf(stderr, "profile: %.1f fps, %.1f logic steps/s | logic %.1f picture %.1f wait %.1f ms a frame, worst %.1f | %ld kB resident\n",
            span ? frames * 1000.0f / span : 0.0f, span ? sumTicks * 1000.0f / span : 0.0f,
            logic / frames, draw / frames, wait / frames, worst, residentKb());
    frames = sumTicks = 0;
    logic = draw = wait = worst = 0;
    since = 0;
}

#ifdef CG_TEST
// ---------------------------------------------------------------- PC test build only
// CG_TEST_KEYS="poll:scancode:d;poll:scancode:u;..."  cabinet scancodes, pushed as real SDL events
// CG_TEST_SHOTS="poll:file.bmp;..."                    what is on the screen
// CG_TEST_EXIT=poll                                    quit there
// A "probe:" line is printed whenever the commands or the menu state change.

static long s_poll = 0;
static int s_x = 0, s_y = 0, s_ammo = 0;
static bool s_inLevel = false;

void testPlayer(int player, int x, int y, int ammo)
{
    if (player != 0) return;
    s_x = x;
    s_y = y;
    s_ammo = ammo;
    s_inLevel = true;
}

bool testKillOnSave()
{
    static int saves = 0;
    const char *n = getenv("CG_TEST_KILL");
    if (!n || ++saves != atoi(n)) return false;
    printf("test: kill at quicksave %d\n", saves);
    return true;
}

void testInput()
{
    ++s_poll;
    const char *keys = getenv("CG_TEST_KEYS");
    for (const char *p = keys; p && *p; )
    {
        long at; int sc; char d;
        if (sscanf(p, "%ld:%d:%c", &at, &sc, &d) == 3 && at == s_poll)
        {
            SDL_Event ev;
            memset(&ev, 0, sizeof ev);
            ev.type = d == 'd' ? SDL_KEYDOWN : SDL_KEYUP;
            ev.key.state = d == 'd' ? SDL_PRESSED : SDL_RELEASED;
            ev.key.keysym.scancode = (SDL_Scancode)sc;
            ev.key.keysym.sym = SDL_GetKeyFromScancode((SDL_Scancode)sc);
            SDL_PushEvent(&ev);
            fprintf(stderr, "test: poll %ld scancode %d %s\n", s_poll, sc, d == 'd' ? "down" : "up");
        }
        p = strchr(p, ';');
        if (p) ++p;
    }

    static const struct { int c; const char *name; } commands[] = {
        {IC_LEFT, "left"}, {IC_UP, "up"}, {IC_RIGHT, "right"}, {IC_DOWN, "down"}, {IC_JUMP, "jump"},
        {IC_POGO, "pogo"}, {IC_FIRE, "fire"}, {IC_RUN, "run"}, {IC_STATUS, "status"}, {IC_BACK, "back"},
        {IC_QUICKSAVE, "qsave"}, {IC_QUICKLOAD, "qload"}};
    std::string now;
    for (int pl = 0; pl < 4; ++pl)
        for (const auto &c : commands)
            if (gInput.getHoldedCommand(pl, c.c))
                now += " p" + std::to_string(pl + 1) + "." + c.name;
    now += gMenuController.active() ? " [menu]" : " [no menu]";
    static std::string last;
    if (now != last)
    {
        last = now;
        fprintf(stderr, "probe: poll %ld:%s\n", s_poll, now.c_str());
    }

    // CG_TEST_STATE=n: the player's position every n polls
    const char *every = getenv("CG_TEST_STATE");
    if (every && atoi(every) > 0 && s_poll % atoi(every) == 0 && s_inLevel)
    {
        fprintf(stderr, "state: poll %ld: x=%d y=%d ammo=%d\n", s_poll, s_x, s_y, s_ammo);
        s_inLevel = false;
    }

    const char *end = getenv("CG_TEST_EXIT");
    if (end && atol(end) == s_poll)
    {
        SDL_Event ev;
        memset(&ev, 0, sizeof ev);
        ev.type = SDL_QUIT;
        SDL_PushEvent(&ev);
        fprintf(stderr, "test: exit at poll %ld\n", s_poll);
    }
}

void testShot(SDL_Renderer *renderer)
{
    const char *shots = getenv("CG_TEST_SHOTS");
    static long done = 0;
    for (const char *p = shots; p && *p; )
    {
        long at; char path[512];
        if (sscanf(p, "%ld:%511[^;]", &at, path) == 2 && at <= s_poll && at > done)
        {
            int w, h;
            SDL_GetRendererOutputSize(renderer, &w, &h);
            SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
            if (s && SDL_RenderReadPixels(renderer, NULL, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch) == 0)
                SDL_SaveBMP(s, path);
            SDL_FreeSurface(s);
            done = at;
        }
        p = strchr(p, ';');
        if (p) ++p;
    }
}
#endif

}
