#include "smu_switch.h"
#include <limits.h>

static void increment(unsigned int *v) { if (*v != UINT_MAX) ++*v; }
void smu_switch_init(struct smu_switch_tracker *t)
{
    if (t) *t = (struct smu_switch_tracker){0};
}
void smu_switch_invalidate(struct smu_switch_tracker *t)
{
    if (t) { t->valid = 0u; t->press_seen = 0u; }
}
int smu_switch_observe(struct smu_switch_tracker *t, const uint8_t *reply,
                       size_t length, struct smu_switch_observation *o)
{
    int was_down, down;
    uint8_t raw;
    if (!t || !o) return -1;
    if (!reply || length != 1u) { smu_switch_invalidate(t); return -1; }
    raw = reply[0];
    *o = (struct smu_switch_observation){0};
    o->raw = raw;
    down = (raw & SMU_SWITCH_POWER_BIT) != 0u;
    o->power_down = (uint8_t)down;
    o->flag_40 = (uint8_t)((raw & SMU_SWITCH_FLAG_40) != 0u);
    if (!t->valid) {
        t->previous = raw;
        t->valid = 1u;
        t->press_seen = 0u;
        o->edge = SMU_SWITCH_BASELINE;
        return 0;
    }
    o->changed = (uint8_t)(raw ^ t->previous);
    was_down = (t->previous & SMU_SWITCH_POWER_BIT) != 0u;
    t->previous = raw;
    o->edge = SMU_SWITCH_STEADY;
    if (!was_down && down) {
        o->edge = SMU_SWITCH_PRESS;
        increment(&t->presses);
        t->press_seen = 1u;
    } else if (was_down && !down) {
        o->edge = SMU_SWITCH_RELEASE;
        increment(&t->releases);
        if (t->press_seen) increment(&t->complete_cycles);
        t->press_seen = 0u;
    }
    return 0;
}
const char *smu_switch_edge_name(enum smu_switch_edge edge)
{
    switch (edge) {
        case SMU_SWITCH_BASELINE: return "baseline";
        case SMU_SWITCH_STEADY: return "steady";
        case SMU_SWITCH_PRESS: return "press";
        case SMU_SWITCH_RELEASE: return "release";
    }
    return "invalid";
}
