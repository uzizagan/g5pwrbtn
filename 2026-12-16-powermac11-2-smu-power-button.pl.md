# Power Mac G5 PCIe: rozpracowanie przycisku Power pod MorphOS

**16 grudnia 2026 · PowerPC · MorphOS · Reverse engineering · SMU**

[English version](2026-12-16-powermac11-2-smu-power-button.en.md)

## Od pomysłu do testów na fizycznym sprzęcie

Projekt rozpoczął się od sugestii developera MorphOS, aby sprawdzić, w jaki sposób Power Mac G5 PCIe (PowerMac11,2) przekazuje systemowi informację o naciśnięciu przedniego przycisku zasilania.

Zamiast zgadywać znaczenie rejestrów i komend, zdecydowaliśmy się porównać działanie oryginalnego sterownika Apple, zrzuty drzewa urządzeń i istniejącą implementację SMU w MorphOS. Udało się przejść od analizy binarnej do komunikacji z prawdziwym kontrolerem SMU oraz natywnego programu reagującego na fizyczne naciśnięcie przycisku.

## Rozpracowanie protokołu SMU

Na PowerMac11,2 z Sorbet Leopard 10.5.9 przeanalizowaliśmy AppleSMU 1.2.1d1. Przy użyciu DTrace zarejestrowano rzeczywistą ścieżkę powiadomienia domeny zarządzania energią XNU (`0x08`).

Analiza sterownika wskazała, że dane przycisku są obsługiwane przez kontroler SMU, a zdarzenie jest przekazywane w odroczonej ścieżce obsługi przerwania.

| Komenda SMU | Funkcja |
|---|---|
| `0xEA` | Odczyt informacji o firmware |
| `0xDC` | Odczyt stanu przełączników |
| `0x78` | Odczyt oczekującego zdarzenia |
| `0xDF` | Konfiguracja zachowania przycisku |

Podstawowe ustalenia są zgodne również z analizą innej wersji sterownika AppleSMU (1.1.1d2). W nowszej wersji zidentyfikowano dodatkową ścieżkę zależną od firmware'u. Jej ostateczne potwierdzenie pod MorphOS wymaga przechwycenia rzeczywistych odpowiedzi zdarzeniowych.

## Testy pod MorphOS

Natywne narzędzie diagnostyczne wykorzystało istniejący transport SMU w Keylargo. Odczyt wersji firmware'u zwrócił 13 bajtów, identycznych z informacją uzyskaną w OS X:

```text
reply=0d00a0851a0067844a0001aa04
comparison_word=0x00a0
```

Następnie zarejestrowano 50 próbek statusu przełączników i cztery pełne cykle fizycznego naciśnięcia i zwolnienia przycisku.

| Stan przycisku | Odczyt SMU |
|---|---|
| Spoczynek | `0x04` |
| Wciśnięty | `0x0C` |
| Pierwsza próbka po zwolnieniu | `0x44` |
| Powrót do spoczynku | `0x04` |

Bit `0x08` odpowiada za obserwowany stan przycisku. Dodatkowy bit `0x40` pojawiający się po zwolnieniu wymaga jeszcze ustalenia dokładnej semantyki; nie traktujemy go samodzielnie jako kolejnego naciśnięcia.

## Od statusu przycisku do reakcji systemu

Przygotowany program SMUPowerButton R6 wykorzystuje pełne przejście stanu przycisku i po potwierdzonym zwolnieniu wywołuje publiczną metodę oszczędzania energii monitora w Intuition.

```text
Fizyczny przycisk Power
          |
          v
         SMU
          |
          v
  Keylargo: odczyt stanu 0xDC
          |
          v
  Detektor naciśnięcia i zwolnienia
          |
          v
  Intuition: MM_EnterPowerSaveMode
```

Fragment rzeczywistego logu z PowerMac11,2:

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

Kompilacja i wykonanie programu na prawdziwym G5 zakończyły się powodzeniem. Log potwierdza wywołanie metod monitora; fizyczne wygaszenie oraz jego wybudzenie wymagają jeszcze osobnego potwierdzenia. Program nie usypia ani nie wyłącza całego komputera.

## Następny krok: obsługa przez IRQ

Analiza obrazu systemowego MorphOS w połączeniu z drzewem urządzeń pozwoliła przyporządkować trzy sprzętowe źródła przerwań:

| Źródło sprzętowe | Funkcja |
|---:|---|
| 48 | Powiadomienia SMU (`smu-interrupt`) |
| 53 | Doorbell transportu SMU |
| 47 | Przełącznik serwisowy (`programmer-switch`) |

Przygotowano przenośny dekoder zdarzeń i adapter, który można podłączyć do istniejącego właściciela SMU. Docelowy sterownik powinien korzystać z mechanizmu zdarzeń, zamiast stale odpytywać kontroler, z zachowaniem obsługi termiki i innych funkcji SMU.

Do zakończenia integracji pozostaje zweryfikowanie rzeczywistego strumienia zdarzeń `0x78` w MorphOS i połączenie go z systemową ścieżką obsługi przerwania. Kod źródłowy, diagnostyka i dokumentacja zostały przygotowane do przekazania developerom MorphOS.

## Stan projektu

- **Potwierdzone sprzętowo:** komunikacja z SMU, odczyt firmware'u i stan fizycznego przycisku w MorphOS.
- **Potwierdzone dynamicznie w OS X:** propagacja zdarzenia Power do systemu operacyjnego.
- **Przygotowane i przetestowane programowo:** dekoder zdarzeń, adapter IRQ i narzędzia testujące monitor.
- **Do ukończenia:** natywna obsługa IRQ, surowe odpowiedzi zdarzeniowe SMU i potwierdzenie fizycznego działania oszczędzania energii monitora.

Pakiet testów obejmuje 198 asercji dekodera, 80 testów adaptera IRQ, regresję 50 rzeczywistych próbek i 138 asercji detektora R6. Testy adaptera IRQ są symulacjami, nie pomiarami działającego handlera sprzętowego.

## Współpraca

Projekt realizowany przez UZi przy wsparciu ChatGPT: przygotowanie i weryfikacja rzeczywistej platformy sprzętowej, analiza binarna wspomagana przez AI, tworzenie kodu C, testowanie natywne oraz przygotowanie materiałów do współpracy z mosteam.

## Odniesienia

- [MorphOS — informacje o wydaniu 3.21](https://morphos-team.net/releasenotes/3.21)
- [MorphOS SDK — monitorclass](https://morphos-team.net/sdk/includes/intuition/monitorclass.html)
- [Linux — sterownik SMU](https://codebrowser.dev/linux/linux/drivers/macintosh/smu.c.html)

*To raport z prac badawczo-rozwojowych, a nie ogłoszenie gotowego sterownika systemowego. Nie udostępnia binariów własnościowych.*
