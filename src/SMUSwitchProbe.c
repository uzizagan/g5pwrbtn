/* PowerMac11,2: finite read-only switch-state test using the already
 * validated shared Keylargo transport. No event queue reads or mode changes.
 */
#include <stdio.h>
#include <string.h>
#include <exec/execbase.h>
#include <exec/libraries.h>
#include <exec/resident.h>
#include <exec/system.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <ppcinline/macros.h>

static struct Library *KeylargoBase;
#define ReadSwitch(tx, rx) \
    LP5(60, LONG, ReadSwitch, \
        ULONG, 0xdcUL, d0, \
        ULONG, 0UL, d1, \
        CONST APTR, tx, a0, \
        ULONG, 1UL, d2, \
        APTR, rx, a1, \
        , KeylargoBase, 0, 0, 0, 0, 0, 0)

static int resident_matches(const char *name, const char *prefix)
{
    const struct Resident *r = FindResident(name);
    if (!r || !r->rt_IdString) return 0;
    return strncmp((const char *)r->rt_IdString, prefix, strlen(prefix)) == 0;
}

int main(int argc, char **argv)
{
    char system[128] = {0}, cpu[32] = {0};
    unsigned int i, changed = 0;
    unsigned char tx = 0, value = 0, previous = 0;
    LONG count;
    int execute = argc == 2 && !strcmp(argv[1], "--sample-powermac11-2");
    if (argc != 1 && !execute) {
        puts("Usage: SMUSwitchProbe [--sample-powermac11-2]");
        return 5;
    }
    NewGetSystemAttrsA(system, sizeof(system)-1u, SYSTEMINFOTYPE_SYSTEM, NULL);
    NewGetSystemAttrsA(cpu, sizeof(cpu)-1u, SYSTEMINFOTYPE_CPUFAMILYNAME, NULL);
    printf("SMUSwitchProbe r3 - %s / %s / Exec %u.%u\n", system, cpu,
           (unsigned)SysBase->LibNode.lib_Version, (unsigned)SysBase->LibNode.lib_Revision);
    KeylargoBase = (struct Library *)OpenResource("keylargo.resource");
    if (strcmp(system,"PowerMac11,2") || strcmp(cpu,"G5") ||
        SysBase->LibNode.lib_Version != 51 || SysBase->LibNode.lib_Revision != 68 ||
        !resident_matches("keylargo.resource","keylargo 50.17 (27.1.2022)") ||
        !resident_matches("smu.resource","smu 50.4 (8.2.2023)") ||
        !KeylargoBase || !OpenResource("smu.resource")) {
        puts("STOP: target identity not verified; no SMU transaction.");
        return 10;
    }
    puts("Expected build/resources: match");
    if (!execute) { puts("END metadata only"); return 0; }
    puts("BEGIN switch state test (0xdc only, at most 50 samples)");
    fflush(stdout);
    for (i=0; i<50u; ++i) {
        if (i==10u) {
            puts("PRESS POWER BRIEFLY NOW, THEN RELEASE - DO NOT HOLD");
            fflush(stdout);
        }
        if (i==30u) {
            puts("PRESS POWER BRIEFLY AGAIN, THEN RELEASE - DO NOT HOLD");
            fflush(stdout);
        }
        printf("sample %02u: ",i);
        fflush(stdout);
        count=ReadSwitch(&tx,&value);
        if (count!=1) {
            printf("STOP: return=%ld; no retry\n",(long)count);
            return 10;
        }
        printf("state=0x%02x power_bit=%u%s\n",(unsigned)value,
               (unsigned)((value>>3)&1u), !i ? " baseline" :
               ((value^previous)&8u) ? " POWER BIT CHANGED" : "");
        if (i && ((value^previous)&8u)) ++changed;
        previous=value;
        fflush(stdout);
        if (i+1u<50u) Delay(10);
    }
    printf("END power_bit_transitions=%u; no event read or power action\n",changed);
    return 0;
}
