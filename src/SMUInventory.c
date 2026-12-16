/* SMU interface inventory for MorphOS/ABox. Read-only metadata only.
 * No raw memory mapping, no SMU commands, no IRQ registration or policy.
 * Native build: gcc -O2 -Wall -Wextra -noixemul SMUInventory.c -o SMUInventory
 * If the installed SDK has no sensors headers, add -DSMU_NO_SENSORS.
 */
#include <stdio.h>
#include <stdint.h>
#include <exec/execbase.h>
#include <exec/libraries.h>
#include <proto/exec.h>
#ifndef SMU_NO_SENSORS
#include <libraries/sensors.h>
#include <utility/tagitem.h>
#include <proto/sensors.h>
struct Library *SensorsBase = NULL;
#endif

#define MAX_NODES 512u
#define MAX_NAME 128u
struct entry {
    char name[MAX_NAME];
    unsigned int type;
    unsigned int version, revision;
    unsigned int truncated_name;
};
static struct entry snapshot[MAX_NODES];

/* The lists are conventional Exec lists. Snapshot while task scheduling
 * is forbidden: no stdio, allocation, callbacks or blocking operations.
 * A fixed bound prevents a long snapshot even on a busy installation.
 */
static void dump_list(const char *label, const struct List *list, int lib_nodes)
{
    const struct Node *node;
    unsigned int n = 0, i;
    int truncated;
    Forbid();
    node = list->lh_Head;
    while (node && node->ln_Succ && n < MAX_NODES) {
        struct entry *entry = &snapshot[n++];
        const char *name = (const char *)node->ln_Name;
        entry->type = (unsigned int)node->ln_Type;
        entry->version = entry->revision = 0;
        if (lib_nodes) {
            const struct Library *lib = (const struct Library *)node;
            entry->version = lib->lib_Version;
            entry->revision = lib->lib_Revision;
        }
        i = 0;
        if (name) {
            while (i + 1u < MAX_NAME && name[i]) {
                unsigned char c = (unsigned char)name[i];
                entry->name[i++] = (char)((c < 32u || c == 127u) ? '?' : c);
            }
        }
        entry->name[i] = '\0';
        entry->truncated_name = name && name[i] != '\0';
        node = node->ln_Succ;
    }
    truncated = node && node->ln_Succ;
    Permit();

    printf("\n[%s] count=%u%s\n", label, n, truncated ? " (truncated)" : "");
    for (i = 0; i < n; ++i) {
        const struct entry *e = &snapshot[i];
        printf("%s type=%u", e->name[0] ? e->name : "(unnamed)", e->type);
        if (lib_nodes) printf(" version=%u.%u", e->version, e->revision);
        if (e->truncated_name) printf(" (name truncated)");
        putchar('\n');
    }
}

#ifndef SMU_NO_SENSORS
#define MAX_SENSOR_ENTRIES 512u
#define MAX_SENSOR_DEPTH 8u
static unsigned int sensor_entries;
static void dump_sensors(APTR parent, unsigned int depth)
{
    struct TagItem filter[] = {
        { SENSORS_Parent, (ULONG)(uintptr_t)parent },
        { TAG_DONE, 0 }
    };
    APTR list, sensor = NULL;
    if (depth >= MAX_SENSOR_DEPTH || sensor_entries >= MAX_SENSOR_ENTRIES) {
        printf("sensor traversal limit reached\n");
        return;
    }
    list = ObtainSensorsList(parent ? filter : NULL);
    if (!list) {
        printf("no sensor list at depth %u\n", depth);
        return;
    }
    while (sensor_entries < MAX_SENSOR_ENTRIES &&
           (sensor = NextSensor(sensor, list, NULL)) != NULL) {
        ULONG type = (ULONG)-1, cls = (ULONG)-1, placement = (ULONG)-1;
        ULONG placement_data = (ULONG)-1, children = 0;
        struct TagItem tags[] = {
            { SENSORS_Type, (ULONG)(uintptr_t)&type },
            { SENSORS_Class, (ULONG)(uintptr_t)&cls },
            { SENSORS_SensorPlacement, (ULONG)(uintptr_t)&placement },
            { SENSORS_SensorPlacementData, (ULONG)(uintptr_t)&placement_data },
            { SENSORS_HasChildSensors, (ULONG)(uintptr_t)&children },
            { TAG_DONE, 0 }
        };
        ULONG known = GetSensorAttr(sensor, tags);
        ++sensor_entries;
        printf("sensor=%u depth=%u class=0x%08lx type=0x%08lx "
               "placement=0x%08lx placement_data=0x%08lx child=%lu known=%lu\n",
               sensor_entries, depth, (unsigned long)cls, (unsigned long)type,
               (unsigned long)placement, (unsigned long)placement_data,
               (unsigned long)children, (unsigned long)known);
        if (children) dump_sensors(sensor, depth + 1u);
    }
    if (sensor_entries >= MAX_SENSOR_ENTRIES) printf("sensor traversal limit reached\n");
    ReleaseSensorsList(list, NULL);
}
static void inventory_sensors(void)
{
    puts("\n[sensors.library]");
    SensorsBase = OpenLibrary("sensors.library", 0);
    if (!SensorsBase) { puts("unavailable"); return; }
    printf("version=%u.%u count=%lu\n",
           (unsigned int)SensorsBase->lib_Version,
           (unsigned int)SensorsBase->lib_Revision,
           (unsigned long)GetSensorsCount(NULL));
    sensor_entries = 0;
    dump_sensors(NULL, 0);
    CloseLibrary(SensorsBase);
    SensorsBase = NULL;
}
#endif

int main(void)
{
    puts("SMUInventory r1 - MorphOS/ABox public metadata only");
    printf("Exec version=%u.%u\n", (unsigned int)SysBase->LibNode.lib_Version,
           (unsigned int)SysBase->LibNode.lib_Revision);
    dump_list("resources", &SysBase->ResourceList, 0);
    dump_list("devices", &SysBase->DeviceList, 1);
    dump_list("libraries", &SysBase->LibList, 1);
#ifndef SMU_NO_SENSORS
    inventory_sensors();
#else
    puts("\n[sensors.library] disabled at build time");
#endif
    puts("END SMUInventory - no SMU transaction performed");
    return 0;
}
