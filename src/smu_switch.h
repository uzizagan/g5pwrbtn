#ifndef G5_SMU_SWITCH_H
#define G5_SMU_SWITCH_H
#include <stddef.h>
#include <stdint.h>

/* Measured 0xdc switch-state stream on PowerMac11,2. Separate from 0x78
 * event replies: the meaning of the observed 0x40 transient is not proven.
 * No I/O, power policy, IRQ handling, or clock policy in this module.
 */
#define SMU_SWITCH_POWER_BIT 0x08u
#define SMU_SWITCH_FLAG_40 0x40u

enum smu_switch_edge {
    SMU_SWITCH_BASELINE = 0,
    SMU_SWITCH_STEADY,
    SMU_SWITCH_PRESS,
    SMU_SWITCH_RELEASE
};
struct smu_switch_tracker {
    uint8_t previous, valid, press_seen;
    unsigned int presses, releases, complete_cycles;
};
struct smu_switch_observation {
    enum smu_switch_edge edge;
    uint8_t raw, power_down, flag_40, changed;
};
void smu_switch_init(struct smu_switch_tracker *tracker);
/* On a lost sample or wake, discard the baseline and incomplete cycle. */
void smu_switch_invalidate(struct smu_switch_tracker *tracker);
/* Does not turn an isolated 0x40 into a press, or count a stale baseline. */
int smu_switch_observe(struct smu_switch_tracker *tracker,
                       const uint8_t *reply, size_t length,
                       struct smu_switch_observation *observation);
const char *smu_switch_edge_name(enum smu_switch_edge edge);
#endif
