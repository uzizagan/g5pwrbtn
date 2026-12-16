# G5pwrbtn — Power Mac G5 PCIe Power button

Research and native C diagnostic tools for MorphOS on PowerMac11,2.

**[Strona projektu / Project website](https://uzizagan.github.io/g5pwrbtn/)** · [English website](https://uzizagan.github.io/g5pwrbtn/en.html)

## Polski

Projekt rozpoczął się od sugestii developera MorphOS, aby rozpracować fizyczny przycisk Power w Power Macu G5 PCIe. Na rzeczywistym PowerMac11,2 potwierdziliśmy komunikację z SMU, odczyt firmware'u i wykrywanie pełnego cyklu naciśnięcia i zwolnienia.

| Status | Wynik |
|---|---|
| Sprzętowo potwierdzone | 4 cykle Power w 50 próbkach stanu przełączników |
| Sprzętowo potwierdzone | Uruchomienie R6 i wywołanie metod monitora |
| Do potwierdzenia | Fizyczne wygaszenie/wybudzenie monitora |
| Osobny etap | Natywna integracja powiadomień SMU z IRQ |

To narzędzia diagnostyczne, nie gotowy sterownik systemowy ani usypianie komputera. Używają ograniczonego, eksperymentalnego dostępu SMU na konkretnym przetestowanym środowisku. MonitorPowerTest nie korzysta z SMU.

- [Raport z prac (PL)](2026-12-16-powermac11-2-smu-power-button.pl.md)
- [Kompilacja i testy (PL/EN)](docs/BUILD-AND-TEST.md)
- [Logi sprzętowe](evidence/README.md)

## English

The project started with a suggestion from a MorphOS developer to investigate the physical Power button on the PCIe Power Mac G5. We confirmed SMU communication, firmware reads and complete physical button press/release cycles on real PowerMac11,2 hardware.

| Status | Result |
|---|---|
| Hardware confirmed | 4 Power cycles across 50 switch-state samples |
| Hardware confirmed | R6 execution and invocation of monitor methods |
| Still to confirm | Physical display blanking and wake |
| Separate integration stage | Native SMU notification/IRQ handling |

These are diagnostic tools, not a finished system driver or a computer suspend implementation. The SMU tools use a limited experimental interface on the specifically tested environment. MonitorPowerTest does not access SMU.

- [Development worklog (EN)](2026-12-16-powermac11-2-smu-power-button.en.md)
- [Build and test instructions (PL/EN)](docs/BUILD-AND-TEST.md)
- [Hardware evidence](evidence/README.md)

## Sources / Źródła

| File | Purpose / Cel |
|---|---|
| [SMUInventory.c](src/SMUInventory.c) | Resource metadata / Metadane zasobów |
| [SMUVersionProbe.c](src/SMUVersionProbe.c) | Fixed firmware query / Odczyt firmware'u |
| [SMUSwitchProbe.c](src/SMUSwitchProbe.c) | Bounded switch-state diagnostics / Ograniczony test przycisku |
| [SMUPowerButton.c](src/SMUPowerButton.c) | R6 single-cycle detector and monitor action / Detekcja jednego cyklu i akcja monitora |
| [MonitorPowerTest.c](src/MonitorPowerTest.c) | Standalone public monitorclass test / Niezależny test monitora |
| [smu_switch.c](src/smu_switch.c) | Portable switch-state decoder / Przenośny dekoder stanu |

The developer-only IRQ integration adapter is not part of this public diagnostic package. No proprietary OS binaries or raw disassemblies are included.

## Quick build on MorphOS / Kompilacja pod MorphOS

Run from the repository root in an SDK shell:

```sh
gcc -std=c99 -O2 -Wall -Wextra -noixemul src/SMUPowerButton.c -o SMUPowerButton
./SMUPowerButton --selftest
```

For the host-only automated tests (C compiler, make, Python 3):

```sh
make check
```

Read the [test instructions](docs/BUILD-AND-TEST.md) before attempting live hardware tests. Keep all guard checks enabled.

## Credits

UZi — project coordination, real hardware and native tests; ChatGPT — assisted analysis, implementation, automated tests and documentation.

**Greetings to the MorphOS team! / UZi pozdrawia mosteam! ;)**

[MIT License](LICENSE) (original project code only).
