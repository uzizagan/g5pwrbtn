#include <assert.h>
#include <stdio.h>
#include <limits.h>
#include "smu_switch.h"
#include "observed_switch_samples.h"

static void feed(struct smu_switch_tracker *t, uint8_t raw, enum smu_switch_edge edge)
{
    struct smu_switch_observation o;
    assert(smu_switch_observe(t,&raw,1,&o)==0);
    assert(o.edge==edge);
    assert(o.raw==raw);
    assert(o.power_down==(uint8_t)((raw&8u)!=0u));
    assert(o.flag_40==(uint8_t)((raw&0x40u)!=0u));
}
int main(void)
{
    struct smu_switch_tracker t;
    struct smu_switch_observation o;
    size_t i;
    unsigned flags=0;
    smu_switch_init(&t);
    for (i=0;i<sizeof(observed);++i) {
        enum smu_switch_edge e=SMU_SWITCH_STEADY;
        if (i==0) e=SMU_SWITCH_BASELINE;
        else if (i==8||i==14||i==27||i==35) e=SMU_SWITCH_PRESS;
        else if (i==9||i==15||i==29||i==36) e=SMU_SWITCH_RELEASE;
        feed(&t,observed[i],e);
        if (observed[i]&0x40u) ++flags;
    }
    assert(t.presses==4 && t.releases==4 && t.complete_cycles==4 && flags==5);
    puts("OK: 50 actual captured samples -> 4 presses, 4 releases, 4 cycles, 5 flag-0x40 samples (incl. baseline)");
    smu_switch_init(&t);
    feed(&t,0x44u,SMU_SWITCH_BASELINE);
    feed(&t,0x04u,SMU_SWITCH_STEADY);
    feed(&t,0x44u,SMU_SWITCH_STEADY);
    feed(&t,0x44u,SMU_SWITCH_STEADY);
    assert(t.presses==0 && t.releases==0 && t.complete_cycles==0);
    feed(&t,0x0cu,SMU_SWITCH_PRESS);
    feed(&t,0x0cu,SMU_SWITCH_STEADY);
    assert(t.presses==1);
    assert(smu_switch_observe(&t,NULL,0,&o)==-1 && !t.valid);
    feed(&t,0x44u,SMU_SWITCH_BASELINE);
    assert(t.complete_cycles==0 && t.releases==0);
    feed(&t,0x0cu,SMU_SWITCH_PRESS);
    feed(&t,0x04u,SMU_SWITCH_RELEASE);
    assert(t.complete_cycles==1);
    smu_switch_invalidate(&t);
    feed(&t,0x0cu,SMU_SWITCH_BASELINE);
    feed(&t,0x44u,SMU_SWITCH_RELEASE);
    assert(t.complete_cycles==1);
    t.presses=UINT_MAX;
    feed(&t,0x0cu,SMU_SWITCH_PRESS);
    assert(t.presses==UINT_MAX);
    puts("OK: duplicate, stale flag, missed sample, initial held button, counter saturation cases");
    return 0;
}
