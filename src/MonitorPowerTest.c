/* Public MorphOS Intuition monitorclass exercise, no SMU I/O.
 * Derived from R6's monitor action. Native ABox only.
 * gcc -std=c99 -O2 -Wall -Wextra -noixemul MonitorPowerTest.c -o MonitorPowerTest
 * Standalone extraction: host mock-tested, not separately run on G5.
 */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#ifdef SMU_PB_NATIVE_MOCK
#include "smu_r6_native_mock.h"
#else
#include <exec/libraries.h>
#include <dos/dos.h>
#include <intuition/intuition.h>
#include <intuition/classes.h>
#include <intuition/monitorclass.h>
#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#endif

struct IntuitionBase *IntuitionBase;

static int cancelled(void)
{
    return (SetSignal(0,0) & SIGBREAKF_CTRL_C) != 0;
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
                   : "Requesting monitor power save; normal input or --wake to restore.");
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
    if (argc == 2 && !strcmp(argv[1], "--test")) return monitor_action(1,1);
    if (argc == 2 && !strcmp(argv[1], "--off")) return monitor_action(1,0);
    if (argc == 2 && !strcmp(argv[1], "--wake")) return monitor_action(0,0);
    puts("Usage: MonitorPowerTest --test | --off | --wake");
    puts("Start with --test (attempt to restore after five seconds).");
    return argc == 1 ? 0 : 5;
}
