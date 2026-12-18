# fds-sim

*Zabawkowy komputer danych w stylu Voyagera: emulator, asembler i stacja naziemna w czystym C.*

[English version: README.md](README.md)

W listopadzie 2026 roku Voyager 1, oddalony o dzień świetlny od Ziemi, wysyłał falę nośną, ale bez danych: rozjechało się kilka ustawień w pamięci jego komputera danych (FDS), tak zwanych wektorów stanu. W latach 2023/24 jedna martwa kość pamięci wyłączyła 256 słów kodu FDS, a inżynierowie musieli przenieść kod w wolne miejsce i ręcznie poprawić wszystkie adresy.

`fds-sim` pozwala zepsuć i naprawić taki komputer na własnym laptopie.

## Zobacz i spróbuj w przeglądarce

Projekt powstał do serii wpisów o Voyagerze na blogu TechSimplified by Bart. Ma pokazać od środka dwie prawdziwe awarie sondy i pozwolić samemu je wywołać i naprawić. Są dwie strony, obie działają bez instalacji:

- **[Konsola fds-sim](https://bartekel.github.io/fds-sim/konsola.html): komputer na pokładzie.** Ten sam emulator w C co w tym repozytorium, skompilowany do WebAssembly. Przyciski odtwarzają scenariusze: zły bit w wektorze stanu (listopad 2026), martwa kość pamięci i przenoszenie kodu (2023/24), szum w kanale. Potem można psuć samemu: `flip`, `diff`, `poke`, `relocate`.
- **[Symulator łącza](https://bartekel.github.io/fds-sim/): droga ramki na Ziemię.** Nośna, modulacja (amplitudowa, częstotliwościowa, fazowa), szum, Doppler, krzywa Lissajous, widmo i odbiornik szukający słowa synchronizacji. Pokazuje, co właściwie znaczy „nośna jest, ramek nie ma”. To osobna strona w JavaScripcie, niezależna od emulatora.

![Scenariusz 01: jeden bit w wektorze stanu, nośna bez ramek i naprawa](docs/fds-sim-scenariusz-01.gif)

To samo w wersji filmowej, z dźwiękami plazmy międzygwiazdowej nagranymi przez Voyagera 1 w tle: [YouTube](https://youtu.be/pSxEyQg49ec). Instrukcje obu stron są w katalogu [`docs/`](docs/), a konsolę buduje `make web` (szczegóły w [`web/build.py`](web/build.py)).

> **To model dydaktyczny, a nie prawdziwy FDS.** Lista rozkazów i oprogramowanie prawdziwego FDS nie są publiczne. Zapożyczone są tylko proporcje i ograniczenia: słowa 16-bitowe, 8K słów pamięci w dwóch bankach, bezpośrednio adresowalne tylko dolne 4K, „rejestry” w zwykłej pamięci RAM, mała lista rozkazów i stały takt na DMA w każdym rozkazie. Cała reszta jest wymyślona.

## Skąd ten projekt

Prowadzę laboratoria z podstaw informatyki i programowania na Politechnice Poznańskiej. Studenci dodają liczby w kodzie U2, przeliczają szesnastkowo, składają sumatory z bramek, piszą pierwsze programy w asemblerze i w C. Co roku ktoś zadaje to samo pytanie: po co mi to, skoro kompilator zrobi to za mnie? Wielu jest też zaskoczonych, że każdy procesor ma własną listę rozkazów.

Voyager jest najlepszą odpowiedzią, jaką znam. Kiedy w 2024 roku padła kość pamięci, inżynierowie nie mieli symulatora ani nowego kompilatora. Mieli pożółkłe wydruki, kartkę z adresami i wiedzę dokładnie z tych zajęć: co to jest słowo, adres, skok, wskaźnik i dlaczego po przeniesieniu kodu każdy z nich trzeba poprawić. W listopadzie 2026 jeden zły bit w pamięci wystarczył, żeby sonda nadawała falę nośną bez żadnej treści.

Zależy mi na budowaniu mostów do świata moich studentów. Przychodzą z telefonami, grami i czatbotami, które piszą za nich kod, więc tablica pełna zer i jedynek wydaje się im muzeum. Nie chcę przez to odpuszczać podstaw ani ich upraszczać do bajki. Wolę dać do ręki dobrą historię i coś, co można samemu zepsuć i naprawić. Żeby jednak przejść przez ten most, i tak trzeba rozumieć bity, adresy i to, co procesor naprawdę wykonuje.

Seria na blogu [TechSimplified by Bart](https://techsimplifiedbybart.substack.com/):

1. [„J23 znowu nadaje”](https://techsimplifiedbybart.substack.com/p/j23-znowu-nadaje): esej o awarii z listopada 2026 i ludziach, którzy ją naprawiali.
2. [„4/0, czyli o brakach w pamięci Voyagera”](https://techsimplifiedbybart.substack.com/p/40-czyli-o-brakach-w-pamieci-voyagera): komputery i pamięć sondy oraz przenoszenie kodu w 2024 roku. To do niego powstała konsola fds-sim.
3. Wpis o sygnale (w przygotowaniu): nośna, modulacja i ramki. Do niego powstał symulator łącza.

Napisałem to wszystko też dla frajdy, bo przy okazji wracam do C po latach.

To samo w wersji filmowej, z dźwiękami plazmy międzygwiazdowej nagranymi przez Voyagera 1 w tle: [YouTube](https://youtu.be/pSxEyQg49ec).

## Kompilacja i uruchomienie

```sh
make          # buduje fdsasm, fds-sim i prog/fds.img
make test     # uruchamia wszystkie scenariusze i sprawdza, czy łącze wraca
./fds-sim prog/fds.img                                   # konsola interaktywna
./fds-sim prog/fds.img scenarios/01_nov2026_state_vector.txt
```

Wystarczy kompilator C99.

## Co jest w środku

| Plik | Co robi |
|---|---|
| `src/isa.h` | lista rozkazów (16 kodów operacji) |
| `src/asm.c` | dwuprzebiegowy asembler, zapisuje obraz pamięci **i tablicę relokacji** |
| `src/cpu.c` | emulator: pobranie, dekodowanie, wykonanie, watchdog, martwe kości pamięci |
| `src/ground.c` | kanał z szumem i odbiornik, który szuka znacznika synchronizacji ramki |
| `src/main.c` | konsola „centrum kontroli”: run, dump, diff, flip, deadchip, relocate... |
| `prog/fds.asm` | program pokładowy: składa ramki telemetrii z danych „czujnika” |
| `scenarios/*.txt` | awarie i naprawy w formie skryptów |

## Scenariusze

1. **`01_nov2026_state_vector`**: przestawia się jeden bit znacznika synchronizacji zapisanego w wektorze stanu. Nośna jest, ramek brak. Sam reset nie pomaga, bo pamięć RAM zachowuje złą wartość. `diff` z obrazem wzorcowym znajduje usterkę, a `fixsv` i `reset` ją naprawiają.
2. **`02_2024_dead_chip`**: umiera 256 słów kodu. Procesor się wywraca, watchdog go resetuje, procesor znów się wywraca. `relocate` przenosi kod w wolne miejsce i dzięki tablicy relokacji poprawia każdy skok, wywołanie i wskaźnik.
3. **`03_noise_and_hamming`**: kanał z szumem. Odbiornik, który wymaga idealnego 32-bitowego znacznika, gubi ramki, a dopuszczenie kilku niezgodnych bitów (odległość Hamminga) utrzymuje synchronizację. Sumy kontrolne pokazują, że synchronizacja to nie korekcja błędów.

## Maszyna

**Mapa pamięci**

| Adres | Zawartość |
|---|---|
| `0x000` | wektor resetu (`JMP start`) |
| `0x001..0x07F` | rejestry specjalne (RAM) |
| `0x080..0x08F` | wektor stanu: znacznik synchronizacji, liczba próbek w ramce |
| `0x100..` | kod pokładowy i zmienne |
| `0x1000..0x1FFF` | górny bank: bufor próbek, dostępny tylko przez wskaźniki |

**Słowo rozkazu:** `[kod operacji:4][argument:12]`

| Kod | Mnemonik | Znaczenie |
|---|---|---|
| 0 | `HLT` | zatrzymanie |
| 1-6 | `LDA STA ADD SUB AND XOR a` | akumulator i pamięć pod adresem `a` |
| 7 | `LDI k` | A = k |
| 8-A | `JMP JZ JNZ a` | skoki |
| B | `JSR a` | M[a] = adres powrotu, PC = a+1 (jak w PDP-8) |
| C | `JMI a` | PC = M[a] (powrót z podprogramu) |
| D, E | `LDX STX a` | przez wskaźnik zapisany pod `a`: jedyna droga do górnego banku |
| F | `IN n OUT WAIT SHL n SHR n PET` | wejście/wyjście, koniec ramki, przesunięcia, watchdog |

**Ramka telemetrii:** znacznik synchronizacji (2 słowa), licznik, 4 próbki, suma kontrolna XOR. 32-bitowy znacznik `0x1ACFFC1D` pochodzi ze współczesnego standardu CCSDS i został wybrany jako dobrze zaprojektowany wzorzec; Voyager używał własnego.

## Ćwiczenia

- Dodaj rozkaz `NOT` albo `ADC`. Co trzeba zmienić w asemblerze, emulatorze i deasemblerze?
- Napisz `relocate-naive`, który poprawia każde słowo, którego dolne 12 bitów wygląda jak adres w przenoszonym bloku. Znajdź program, który się przez to zepsuje. Po co linkerowi tablica relokacji?
- Uszkodź kość z wektorem stanu zamiast kodu. Co jeszcze da się zrobić?
- Zastąp sumę XOR kodem Hamminga (7,4) i popraw pojedyncze błędy w scenariuszu 3.
- Przepisz emulator na Pythona i porównaj: co w C było łatwiejsze, a co trudniejsze?

## Źródła

- R. Ludwig, J. Taylor, *Voyager Telecommunications*, JPL DESCANSO: https://voyager.gsfc.nasa.gov/Library/DeepCommo_Chapter3--141029.pdf
- NASA, *Computers in Spaceflight*, rozdz. 6: https://www.nasa.gov/wp-content/uploads/static/history/computers/Ch6-2.html
- Blog NASA o misji Voyager, listopad i grudzień 2026: https://science.nasa.gov/blogs/voyager/
- Wpis na blogu: [J23 znowu nadaje](https://techsimplifiedbybart.substack.com/p/j23-znowu-nadaje)

## Licencja

MIT, patrz plik `LICENSE`.
