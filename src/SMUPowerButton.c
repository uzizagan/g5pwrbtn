/*
 * R6: PowerMac11,2 MorphOS, one short press -> monitor power save.
 * No computer sleep/shutdown. No IRQ installation. At most 50 reads
 * of the previously verified 0xdc switch state, never event read.
 *
 * Native: gcc -std=c99 -O2 -Wall -Wextra -noixemul SMUPowerButton.c -o SMUPowerButton
 * Host logic test: cc -std=c99 -Wall -Wextra -DSMU_PB_HOST_TEST SMUPowerButton.c -o test
 */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define MAX_SAMPLES 50u
#define MAX_DOWN_SAMPLES 5u
enum phase { BASELINE, ARMED, DOWN, COMPLETE, STOPPED };
struct session { enum phase phase; unsigned idle, held, samples; };
/* No 0x40 interpretation here: require a real 0->1->0 transition of bit 3.
 * Max held samples is a diagnostic guard, not a hardware hold timeout. */
static enum phase sample(struct session *s, uint8_t raw)
{
    int down = (raw & 0x08u) != 0;
    if (s->phase == COMPLETE || s->phase == STOPPED) return s->phase;
    if (s->samples >= MAX_SAMPLES) return s->phase = STOPPED;
    ++s->samples;
    switch(s->phase) {
    case BASELINE:
        if (down) return s->phase = STOPPED; /* button held at start */
        if (++s->idle >= 2u) s->phase = ARMED;
        break;
    case ARMED:
        if (down) { s->phase = DOWN; s->held = 1u; }
        break;
    case DOWN:
        if (!down) s->phase = COMPLETE;
        else if (++s->held >= MAX_DOWN_SAMPLES) s->phase = STOPPED;
        break;
    default: s->phase = STOPPED; break;
    }
    if (s->samples >= MAX_SAMPLES && s->phase != COMPLETE)
        s->phase = STOPPED;
    return s->phase;
}

static unsigned checks;
#define CHECK(cond) do { ++checks; if (!(cond)) { \
    printf("FAIL line %d: %s\n", __LINE__, #cond); return 10; } \
} while(0)

static int selftest(void)
{
    struct session s = {0};
    unsigned i;
    const uint8_t observed[] = {0x44,0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x0c,0x44};
    for (i=0; i<sizeof(observed); ++i) {
        enum phase p = sample(&s, observed[i]);
        CHECK(p != STOPPED);
        CHECK((p == COMPLETE) == (i+1u == sizeof(observed)));
    }
    CHECK(s.samples == 10u);
    CHECK(sample(&s, 0x0c) == COMPLETE && s.samples == 10u);
    s = (struct session){0};
    CHECK(sample(&s, 0x0c) == STOPPED);
    CHECK(sample(&s, 0x44) == STOPPED && s.samples == 1u);
    s = (struct session){0};
    for (i=0; i<MAX_SAMPLES; ++i)
        CHECK(sample(&s, (i & 1u) ? 0x44 : 0x04) != COMPLETE);
    CHECK(s.phase == STOPPED && s.samples == MAX_SAMPLES);
    CHECK(sample(&s, 0x0c) == STOPPED && s.samples == MAX_SAMPLES);
    s = (struct session){0};
    CHECK(sample(&s, 0x04) == BASELINE);
    CHECK(sample(&s, 0x04) == ARMED);
    for (i=0; i<MAX_DOWN_SAMPLES-1u; ++i)
        CHECK(sample(&s, 0x0c) == DOWN);
    CHECK(sample(&s, 0x0c) == STOPPED);
    CHECK(sample(&s, 0x44) == STOPPED);
    s = (struct session){0};
    CHECK(sample(&s, 0x04) == BASELINE);
    CHECK(sample(&s, 0x44) == ARMED);
    CHECK(sample(&s, 0x0c) == DOWN);
    CHECK(sample(&s, 0x04) == COMPLETE); /* no transient flag required */
    s = (struct session){0};
    for (i=0; i<48u; ++i) CHECK(sample(&s, 0x04) != STOPPED);
    CHECK(sample(&s, 0x0c) == DOWN);
    CHECK(sample(&s, 0x44) == COMPLETE && s.samples == 50u);
    printf("OK: %u checks, captured-status replay / single-cycle logic only\n", checks);
    return 0;
}

#ifdef SMU_PB_HOST_TEST
int main(void) { return selftest(); }
#else
#ifdef SMU_PB_NATIVE_MOCK
#include "smu_r6_native_mock.h"
#else
#include <exec/execbase.h>
#include <exec/libraries.h>
#include <exec/resident.h>
#include <exec/system.h>
#include <dos/dos.h>
#include <intuition/intuition.h>
#include <intuition/classes.h>
#include <intuition/monitorclass.h>
#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <ppcinline/macros.h>
#endif

struct IntuitionBase *IntuitionBase;
static struct Library *KeylargoBase;

/* Fixed narrow command from R3, already exercised on this physical model.
 * Not a public SMU API. The actual transport can block without timeout. */
#ifdef SMU_PB_NATIVE_MOCK
#define ReadSwitch(tx, rx) mock_read(tx, rx)
#else
#define ReadSwitch(tx, rx) \
    LP5(60, LONG, ReadSwitch, \
        ULONG, 0xdcUL, d0, \
        ULONG, 0UL, d1, \
        CONST APTR, tx, a0, \
        ULONG, 1UL, d2, \
        APTR, rx, a1, \
        , KeylargoBase, 0, 0, 0, 0, 0, 0)
#endif

static int resident_matches(const char *name, const char *prefix)
{
    const struct Resident *r = FindResident(name);
    return r && r->rt_IdString &&
        !strncmp((const char *)r->rt_IdString, prefix, strlen(prefix));
}

static int target_verified(void)
{
    char system[128] = {0}, cpu[32] = {0};
    NewGetSystemAttrsA(system, sizeof(system)-1u, SYSTEMINFOTYPE_SYSTEM, NULL);
    NewGetSystemAttrsA(cpu, sizeof(cpu)-1u, SYSTEMINFOTYPE_CPUFAMILYNAME, NULL);
    printf("SMUPowerButton R6 - %s / %s / Exec %u.%u\n", system, cpu,
           (unsigned)SysBase->LibNode.lib_Version,
           (unsigned)SysBase->LibNode.lib_Revision);
    KeylargoBase = (struct Library *)OpenResource("keylargo.resource");
    if (strcmp(system,"PowerMac11,2") || strcmp(cpu,"G5") ||
        SysBase->LibNode.lib_Version != 51 || SysBase->LibNode.lib_Revision != 68 ||
        !resident_matches("keylargo.resource","keylargo 50.17 (27.1.2022)") ||
        !resident_matches("smu.resource","smu 50.4 (8.2.2023)") ||
        !KeylargoBase || !OpenResource("smu.resource")) {
        puts("STOP: target identity not verified; no SMU transaction.");
        return 0;
    }
    puts("Expected build/resources: match");
    return 1;
}

static int cancelled(void)
{
    return (SetSignal(0,0) & SIGBREAKF_CTRL_C) != 0;
}

/* Return 0 only on a complete short press/release; don't submit another
 * transfer on an error, a long hold, timeout or operator cancellation. */
static int wait_button(void)
{
    struct session s = {0};
    unsigned char tx = 0, raw = 0;
    puts("Keep Power released until ARMED. Then press briefly and release.");
    fflush(stdout);
    while (s.phase != COMPLETE && s.phase != STOPPED) {
        enum phase old = s.phase;
        LONG n;
        if (cancelled()) { puts("CANCELLED"); return 5; }
        printf("sample %02u: ",s.samples);
        fflush(stdout);
        n = ReadSwitch(&tx, &raw);
        if (n != 1) {
            printf("STOP: read returned %ld; no retry\n",(long)n);
            return 10;
        }
        printf("0x%02x\n",(unsigned)raw);
        sample(&s, raw);
        if (old != s.phase) {
            if (s.phase == ARMED) puts("ARMED: press POWER briefly now");
            if (s.phase == DOWN) puts("PRESS detected; release now");
        }
        fflush(stdout);
        if (s.phase != COMPLETE && s.phase != STOPPED) Delay(10);
    }
    if (cancelled()) { puts("CANCELLED"); return 5; }
    if (s.phase != COMPLETE) {
        puts("STOP: no complete short cycle (initial hold / long hold / sample limit).");
        return 5;
    }
    puts("POWER_BUTTON_COMPLETE: one physical press/release; SMU sampling stopped.");
    return 0;
}

/* Public Intuition monitorclass, only the monitor of the default public
 * screen. SDK guarantees the installed monitor object remains valid
 * after acquisition. Never touch MMIO or execute an arbitrary command. */
static int monitor_action(int sleep, int timed)
{
    struct Screen *screen;
    Object *monitor;
    ULONG attr = 0, code;
    unsigned i;
    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library",51);
    if (!IntuitionBase) { puts("STOP: no intuition.library v51+"); return 10; }
    screen = LockPubScreen(NULL);
    if (!screen) {
        puts("STOP: default public screen unavailable");
        CloseLibrary((struct Library *)IntuitionBase);
        return 10;
    }
    if (!GetAttr(SA_MonitorObject,(Object *)screen,&attr)) attr = 0;
    UnlockPubScreen(NULL,screen);
    monitor = (Object *)(uintptr_t)attr;
    if (!monitor) {
        puts("STOP: no monitor object");
        CloseLibrary((struct Library *)IntuitionBase);
        return 10;
    }
    if (sleep && cancelled()) {
        puts("CANCELLED before display action");
        CloseLibrary((struct Library *)IntuitionBase);
        return 5;
    }
    if (sleep) {
        puts(timed ? "Requesting monitor power save; restore requested after 5 s."
                   : "Requesting monitor power save; normal input or --wake-display to restore.");
        fflush(stdout);
        code = (ULONG)DoMethod(monitor,(ULONG)MM_EnterPowerSaveMode);
        printf("MM_EnterPowerSaveMode returned 0x%08lx (verify display physically)\n",(unsigned long)code);
    }
    if (sleep && timed) {
        /* No SMU transactions during wait; this is a timed recovery attempt,
         * not a guarantee if the graphics driver or system hangs. */
        for (i=0;i<25u && !cancelled();++i) Delay(10);
    }
    if (!sleep || timed) {
        code = (ULONG)DoMethod(monitor,(ULONG)MM_ExitBlanker);
        printf("MM_ExitBlanker returned 0x%08lx (verify restored image)\n",(unsigned long)code);
    }
    CloseLibrary((struct Library *)IntuitionBase);
    return 0;
}

int main(int argc, char **argv)
{
    const char *arg = argc==2 ? argv[1] : "";
    int rc;
    if (argc==2 && !strcmp(arg,"--selftest")) return selftest();
    if (argc==2 && !strcmp(arg,"--wake-display")) return monitor_action(0,0);
    if (argc==2 && !strcmp(arg,"--display-test")) return monitor_action(1,1);
    if (argc!=1 && (argc!=2 ||
        (strcmp(arg,"--button-test") && strcmp(arg,"--button-display-test") &&
         strcmp(arg,"--button-display")))) {
        puts("Usage: SMUPowerButton [--selftest|--display-test|--wake-display|"
             "--button-test|--button-display-test|--button-display]");
        return 5;
    }
    if (!target_verified()) return 10;
    if (argc==1) { puts("END metadata only; no SMU I/O or display action"); return 0; }
    rc=wait_button();
    if (rc) return rc;
    if (!strcmp(arg,"--button-test")) {
        puts("END log-only; display unchanged");
        return 0;
    }
    return monitor_action(1,!strcmp(arg,"--button-display-test"));
}
#endif
