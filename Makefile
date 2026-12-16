CC ?= cc
PYTHON ?= python3
CPPFLAGS += -Isrc
CFLAGS ?= -O2
STRICT = -std=c99 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
BUILD = build
MORPHOS_CC ?= ppc-morphos-gcc
MORPHOS_FLAGS ?= -O2 -noixemul -std=c99 -Wall -Wextra
NATIVE_TOOLS = SMUInventory SMUVersionProbe SMUSwitchProbe SMUPowerButton MonitorPowerTest

.PHONY: all check morphos clean
all: check

$(BUILD):
	mkdir -p $@

$(BUILD)/test_smu_switch: src/smu_switch.c src/smu_switch.h tests/test_smu_switch.c tests/observed_switch_samples.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(STRICT) src/smu_switch.c tests/test_smu_switch.c -o $@

$(BUILD)/test_smu_oneshot: src/SMUPowerButton.c | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(STRICT) -DSMU_PB_HOST_TEST $< -o $@

$(BUILD)/test_smu_native_mock: src/SMUPowerButton.c tests/smu_r6_native_mock.h | $(BUILD)
	$(CC) $(CPPFLAGS) -Itests $(CFLAGS) $(STRICT) -DSMU_PB_NATIVE_MOCK $< -o $@

$(BUILD)/test_monitor_native_mock: src/MonitorPowerTest.c tests/smu_r6_native_mock.h | $(BUILD)
	$(CC) $(CPPFLAGS) -Itests $(CFLAGS) $(STRICT) -Wno-unused-function -Wno-unused-variable -DSMU_PB_NATIVE_MOCK $< -o $@

check: $(BUILD)/test_smu_switch $(BUILD)/test_smu_oneshot $(BUILD)/test_smu_native_mock $(BUILD)/test_monitor_native_mock
	$(BUILD)/test_smu_switch
	$(BUILD)/test_smu_oneshot
	$(PYTHON) tests/test_r6_wrapper.py $(BUILD)/test_smu_native_mock
	$(PYTHON) tests/test_monitor_wrapper.py $(BUILD)/test_monitor_native_mock

morphos: $(addprefix $(BUILD)/,$(NATIVE_TOOLS))

$(addprefix $(BUILD)/,$(NATIVE_TOOLS)): $(BUILD)/%: src/%.c | $(BUILD)
	$(MORPHOS_CC) $(CPPFLAGS) $(MORPHOS_FLAGS) $< -o $@

clean:
	rm -rf $(BUILD)
