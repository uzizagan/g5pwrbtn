# Power Mac G5 PCIe: investigating Power button support in MorphOS

**December 16, 2026 · PowerPC · MorphOS · Reverse engineering · SMU**

[Wersja polska](2026-12-16-powermac11-2-smu-power-button.pl.md)

## From an idea to real hardware testing

This project started with a suggestion from a MorphOS developer to investigate how the PCIe Power Mac G5 (PowerMac11,2) reports its physical front-panel Power button to the operating system.

Rather than guessing register and command semantics, we compared Apple's original driver, device-tree data and the existing MorphOS SMU implementation. The investigation progressed from static binary analysis to real SMU communication and a native diagnostic program responding to physical button presses.

## Reconstructing the SMU protocol

On a PowerMac11,2 running Sorbet Leopard 10.5.9, we analyzed AppleSMU 1.2.1d1. DTrace captured the real Power notification path through to the XNU root power domain (notification `0x08`).

Driver analysis indicates that the physical button is handled by the SMU controller, and the event is delivered through deferred interrupt processing.

| SMU command | Function |
|---|---|
| `0xEA` | Read firmware information |
| `0xDC` | Read switch state |
| `0x78` | Read a pending event |
| `0xDF` | Configure Power button behavior |

The fundamental findings also agree with an analysis of another AppleSMU version (1.1.1d2). The newer version contains an additional firmware-dependent path. Its behavior on MorphOS still needs validation with actual raw event replies.

## Testing on MorphOS

A native diagnostic tool used the existing SMU transport in Keylargo. The firmware query returned 13 bytes identical to the data obtained in OS X:

```text
reply=0d00a0851a0067844a0001aa04
comparison_word=0x00a0
```

We then recorded 50 switch-state samples containing four complete physical button press/release cycles.

| Button state | SMU switch value |
|---|---|
| Idle | `0x04` |
| Pressed | `0x0C` |
| First sample after release | `0x44` |
| Idle again | `0x04` |

Bit `0x08` corresponds to the observed physical button state. The additional `0x40` flag appearing after release still requires further investigation; we do not interpret it alone as another press.

## From button state to an operating system action

The SMUPowerButton R6 diagnostic observes a complete press/release cycle and then invokes the public monitor power-saving method in Intuition.

```text
Physical Power button
         |
         v
        SMU
         |
         v
  Keylargo: 0xDC switch-state read
         |
         v
  Press and release detector
         |
         v
  Intuition: MM_EnterPowerSaveMode
```

Excerpt from an actual PowerMac11,2 capture:

```text
sample 05: 0x0c
PRESS detected; release now
sample 06: 0x0c
sample 07: 0x44
POWER_BUTTON_COMPLETE
SMU sampling stopped.
Requesting monitor power save...
MM_EnterPowerSaveMode returned 0x00000000
MM_ExitBlanker returned 0x00000000
```

Native compilation and program execution succeeded on the real G5. The log demonstrates invocation of the monitor methods; physical monitor blanking and wake behavior still require separate confirmation. This diagnostic does not suspend or shut down the computer.

## Next step: IRQ-driven support

Analysis of the MorphOS boot image, combined with the actual device tree, identified three hardware interrupt sources:

| Hardware source | Purpose |
|---:|---|
| 48 | SMU notifications (`smu-interrupt`) |
| 53 | SMU transport doorbell |
| 47 | Service switch (`programmer-switch`) |

A portable event decoder and an integration adapter for the existing SMU owner have been implemented. The final system driver should use the existing event-driven path rather than continuous polling, while preserving thermal management and the other SMU functions.

The remaining integration task is to verify the real `0x78` event stream on MorphOS and connect it to the system's interrupt handling. Source code, diagnostic tools and documentation have been packaged for the MorphOS developers.

## Project status

- **Confirmed on real hardware:** SMU transport, firmware read and physical switch-state detection under MorphOS.
- **Dynamically verified on OS X:** propagation of a Power event to the operating system.
- **Implemented and software-tested:** event decoder, IRQ adapter and monitor test tools.
- **In progress:** native IRQ integration, raw SMU event capture and physical verification of monitor power-saving behavior.

The test suite includes 198 decoder assertions, 80 IRQ adapter checks, regression replay of 50 real switch samples, and 138 R6 detector assertions. The IRQ adapter checks are simulations, not hardware IRQ measurements.

## Collaboration

Project by UZi with ChatGPT assistance: real hardware preparation and testing, AI-assisted binary analysis, C code implementation, native verification, and documentation for collaboration with mosteam.

## References

- [MorphOS 3.21 release notes](https://morphos-team.net/releasenotes/3.21)
- [MorphOS SDK — monitorclass](https://morphos-team.net/sdk/includes/intuition/monitorclass.html)
- [Linux — SMU driver](https://codebrowser.dev/linux/linux/drivers/macintosh/smu.c.html)

*This is a research and development worklog, not an announcement of a completed system driver. No proprietary binaries are distributed.*
