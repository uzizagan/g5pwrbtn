/* PowerMac11,2 - first, deliberately fixed read-only SMU version probe.
 * Based on offline review of the supplied boot.img. Not a public SDK API.
 * No event reads, no configurable command, no MMIO or IRQ hooks.
 * Compile on MorphOS: gcc -O2 -Wall -Wextra -noixemul SMUVersionProbe.c -o SMUVersionProbe
 */
#include <stdio.h>
#include <string.h>
#include <exec/execbase.h>
#include <exec/libraries.h>
#include <exec/resident.h>
#include <exec/system.h>
#include <proto/exec.h>
#include <ppcinline/macros.h>

static struct Library *KeylargoBase;

/* The analyzed Keylargo version has a shared synchronous transport.
 * Keep the command fixed in this probe; no general command sender exposed.
 */
#define ReadVersion(txptr, rxptr) \
    LP5(60, LONG, ReadVersion, \
        ULONG, 0xeaUL, d0, \
        ULONG, 0UL, d1, \
        CONST APTR, txptr, a0, \
        ULONG, 13UL, d2, \
        APTR, rxptr, a1, \
        , KeylargoBase, 0, 0, 0, 0, 0, 0)

static int check_resident(const char *name, const char *prefix)
{
    const struct Resident *r = FindResident(name);
    if (!r || !r->rt_IdString) {
        printf("%s: no resident identification, not validated\n", name);
        return 0;
    }
    printf("%s: %.80s\n", name, (const char *)r->rt_IdString);
    return strncmp((const char *)r->rt_IdString, prefix, strlen(prefix)) == 0;
}

int main(int argc, char **argv)
{
    int execute, valid;
    unsigned int i;
    unsigned char tx_dummy = 0;
    unsigned char reply[13] = {0};
    char system[128] = {0}, cpu[32] = {0};
    LONG count;

    execute = argc == 2 && !strcmp(argv[1], "--read-version-powermac11-2");
    if (argc != 1 && !execute) {
        puts("Usage: SMUVersionProbe [--read-version-powermac11-2]");
        return 5;
    }
    printf("SMUVersionProbe r2 - %s\n", execute ? "one version read requested" : "metadata only");
    printf("Exec %u.%u\n", (unsigned)SysBase->LibNode.lib_Version,
           (unsigned)SysBase->LibNode.lib_Revision);
    (void)NewGetSystemAttrsA(system, sizeof(system) - 1u, SYSTEMINFOTYPE_SYSTEM, NULL);
    (void)NewGetSystemAttrsA(cpu, sizeof(cpu) - 1u, SYSTEMINFOTYPE_CPUFAMILYNAME, NULL);
    printf("System: %s\nCPU family: %s\n", system, cpu);
    valid = SysBase->LibNode.lib_Version == 51 && SysBase->LibNode.lib_Revision == 68;
    valid &= strcmp(cpu, "G5") == 0;
    valid &= strcmp(system, "PowerMac11,2") == 0;
    valid &= check_resident("keylargo.resource", "keylargo 50.17 (27.1.2022)");
    valid &= check_resident("smu.resource", "smu 50.4 (8.2.2023)");
    KeylargoBase = (struct Library *)OpenResource("keylargo.resource");
    if (!KeylargoBase || !OpenResource("smu.resource")) valid = 0;
    printf("Expected build/resources: %s\n", valid ? "match" : "NOT VERIFIED");
    if (!valid) {
        puts("STOP: target identity not verified; no SMU transaction.");
        return 10;
    }
    if (!execute) {
        puts("END metadata only - no SMU transaction.");
        return 0;
    }
    /* The option confirms the verified hardware and supplied boot image.
     * The public release also requires the exact observed system string.
     * These checks still do not prove ABI or image identity.
     * This call is synchronous; its private doorbell polling can wait
     * indefinitely if the hardware does not answer. No forced cancel.
     */
    puts("BEGIN read of firmware version (0xea only)");
    fflush(stdout);
    count = ReadVersion(&tx_dummy, reply);
    printf("transport return=%ld\n", (long)count);
    if (count != (LONG)sizeof(reply)) {
        puts("STOP: unexpected reply length or transport error; no retry.");
        return 10;
    }
    printf("reply=");
    for (i = 0; i < sizeof(reply); ++i) printf("%02x", (unsigned)reply[i]);
    printf("\ncomparison_word=0x%04x\n", ((unsigned)reply[1] << 8) | (unsigned)reply[2]);
    puts("END version read only; power event not read.");
    return 0;
}
