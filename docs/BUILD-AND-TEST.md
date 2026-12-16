# Kompilacja i testy / Build and testing

[README](../README.md) · [Evidence / Logi](../evidence/README.md)

## Polski

### Wymagania

- MorphOS SDK z GCC; na testowanym systemie GCC 9.5.0.
- Testy SMU: PowerMac11,2 (G5 PCIe), Exec 51.68, keylargo.resource 50.17 (27.1.2022), smu.resource 50.4 (8.2.2023) i ten sam sprawdzony obraz systemu.
- Sama zgodność numerów wersji nie gwarantuje identycznego ABI. Nie wyłączaj kontroli platformy. To prywatny, eksperymentalny interfejs diagnostyczny, a nie publiczne API SDK.
- Zapisz pracę przed testem. Nie uruchamiaj prób SMU równocześnie ani w autostarcie. Transport może się zablokować bez ograniczenia czasowego.
- MonitorPowerTest korzysta wyłącznie z publicznego monitorclass i nie wymaga tego SMU.

### Kompilacja

Polecenia z katalogu repozytorium, w powłoce SDK:

```sh
gcc -std=c99 -O2 -Wall -Wextra -noixemul src/SMUPowerButton.c -o SMUPowerButton
gcc -std=c99 -O2 -Wall -Wextra -noixemul src/MonitorPowerTest.c -o MonitorPowerTest
gcc -std=c99 -O2 -Wall -Wextra -noixemul src/SMUInventory.c -o SMUInventory
gcc -std=c99 -O2 -Wall -Wextra -noixemul src/SMUVersionProbe.c -o SMUVersionProbe
gcc -std=c99 -O2 -Wall -Wextra -noixemul src/SMUSwitchProbe.c -o SMUSwitchProbe
```

Wersja publiczna SMUVersionProbe ma dodatkową kontrolę dokładnej nazwy modelu, zgodną z R6; zmiany tej nie testowano jeszcze natywnie.

Nie dodawaj `-lamiga`: na naszym SDK polecenie bez tej biblioteki działało. Przy braku nagłówków sensors w SDK można dodać `-DSMU_NO_SENSORS` przy kompilacji SMUInventory.

Alternatywnie: `make morphos MORPHOS_CC=gcc` na MorphOS albo `make morphos` z cross-kompilatorem ppc-morphos-gcc. Programy trafią do build/.

### Testy

Zacznij od samodzielnych, bezsprzętowych testów `make check` na hoście oraz `./SMUPowerButton --selftest` na MorphOS. Uruchomienie bez parametrów nie rozpoczyna testu SMU.

1. `./SMUInventory` — metadane; brak transakcji SMU.
2. `./SMUVersionProbe` — identyfikacja środowiska; domyślnie brak transakcji.
3. `./SMUPowerButton --button-test` — tylko obserwacja przycisku na wcześniej sprawdzonym środowisku. Poczekaj na ARMED, krótko naciśnij i puść Power. Nie przytrzymuj przycisku. Przy komunikacie STOP nie ponawiaj automatycznie.
4. `./MonitorPowerTest --test` — żądanie oszczędzania monitora domyślnego ekranu; po ok. 5 s próba przywrócenia obrazu. Przygotuj niezależną konsolę na wypadek problemu z obrazem.
5. `./SMUPowerButton --button-display-test` — po pełnym cyklu Power wykonuje analogiczny test monitora. Żądanie przywrócenia obrazu: `./SMUPowerButton --wake-display`.

R6 ogranicza liczbę próbek i nie odczytuje kolejki zdarzeń ani nie zmienia trybu SMU. Limit próbek nie oznacza timeoutu pojedynczej transakcji. Zera zwracane przez monitorclass nie dowodzą fizycznego zadziałania DPMS. Tryby bez czasowego przywracania są przeznaczone dopiero do testów po potwierdzeniu działania trybu czasowego. Nie ma obsługi uśpienia/wyłączenia całego komputera.

## English

### Requirements

- MorphOS SDK with GCC (9.5.0 was used on the original test system).
- SMU tests: previously verified PowerMac11,2 with Exec 51.68, Keylargo 50.17 (27.1.2022), SMU 50.4 (8.2.2023), and the same known system image.
- Matching version strings alone do not prove ABI identity. Keep all platform guards enabled. The diagnostic SMU transport is experimental, not a public SDK API.
- Save work first; do not run SMU tests concurrently or at startup. The transport can block without a bounded timeout.
- MonitorPowerTest uses only public monitorclass methods and does not access SMU.

### Build

The public SMUVersionProbe adds an exact model-string guard matching R6; this small change has not been tested natively.

Use the five GCC commands provided in the Polish build section above from the SDK shell. Do not add `-lamiga`. If sensors headers are unavailable, compile SMUInventory with `-DSMU_NO_SENSORS`.

Alternatively, use `make morphos MORPHOS_CC=gcc` on MorphOS or `make morphos` with ppc-morphos-gcc. Output is in build/.

### Testing

Start with `make check` on a host and `./SMUPowerButton --selftest` on MorphOS. Neither accesses physical SMU hardware. The programs do not start a live SMU test by default.

1. `./SMUInventory`: metadata only.
2. `./SMUVersionProbe`: environment identification; no transaction by default.
3. `./SMUPowerButton --button-test`: log-only observation on the previously verified environment. Wait for ARMED, briefly press and release Power. Never hold the button. Do not automatically retry after STOP.
4. `./MonitorPowerTest --test`: request power saving for the default public screen's monitor, then attempt restoration in approximately five seconds. Have a separate console available in case of display problems.
5. `./SMUPowerButton --button-display-test`: the same timed monitor test after a completed Power press/release. To request restoration: `./SMUPowerButton --wake-display`.

R6 bounds its sample count; it does not consume the event queue or change the SMU mode. A bounded number of samples does not guarantee a transaction timeout. A zero return from a monitor method does not prove hardware DPMS. Untimed display power-save modes should only be tried after verifying timed restoration. There is no system suspend or shutdown implementation.

## Host regression / Regresja na hoście

```sh
make check
```

Requires a C99 compiler, make and Python 3. This runs the captured switch-state replay, the R6 detector assertions and mock-only native/monitor wrapper tests. It does not access a physical Power Mac or validate the real MorphOS SDK ABI. See [the recorded result](../evidence/host-tests.txt).
