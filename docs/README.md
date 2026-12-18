# Symulator łącza Voyagera

*Nośna, modulacja, szum i słowo synchronizacji w jednej stronie HTML.*

**Na żywo:** https://bartekel.github.io/fds-sim/

Obok jest [konsola fds-sim](https://bartekel.github.io/fds-sim/konsola.html): sam emulator komputera FDS w przeglądarce (WebAssembly), z przyciskami do odtwarzania scenariuszy i instrukcją na stronie. Budowanie: `make web`.

[English summary below](#english)

`fds-sim` w katalogu głównym emuluje komputer danych FDS, czyli to, co dzieje się na pokładzie. Ta strona pokazuje, co dzieje się potem: jak bity z ramki telemetrii trafiają na falę nośną, przelatują prawie 26 miliardów kilometrów i jak odbiornik na Ziemi szuka w nich początku każdej ramki. To ten sam przypadek, który w listopadzie 2026 opisywano zdaniem „nośna jest, ramek nie ma”.

Wszystko jest w jednym pliku `index.html`, bez serwera i bez zewnętrznych bibliotek. Można go otworzyć prosto z dysku w przeglądarce.

## Co jest na ekranie

1. **Meldunek w bitach.** Wpisany tekst zamienia się na bajty (UTF-8) i bity. Ramka zaczyna się od 32-bitowego słowa synchronizacji, po nim 12 bajtów danych.
2. **Modulacja.** Amplitudowa (jak latarka i alfabet Morse'a), częstotliwościowa (jak stary modem) albo fazowa (jak Voyager). Przejście między bitami może być skokowe albo łagodne (podniesiony cosinus).
3. **Oscyloskop.** Sygnał, który dociera do anteny, z szumem i bez.
4. **Kanał.** Stosunek sygnału do szumu, przesunięcie Dopplera i tempo symulacji.
5. **Krzywa Lissajous.** Fala wzorcowa w odbiorniku kontra sygnał z sondy, z pętlą fazową do włączenia i wyłączenia.
6. **Widmo.** Gdzie leży energia sygnału.
7. **Odbiornik.** Szuka słowa synchronizacji z zadaną tolerancją niezgodnych bitów, oddaje dane po dwóch kolejnych słowach i potwierdza po trzecim.

Na dole jest dziennik zdarzeń.

## Doświadczenia

1. **Ile szumu wytrzyma łącze.** Przesuwaj w lewo suwak stosunku sygnału do szumu. Przy 0 dB na oscyloskopie widać głównie szum, a meldunek dalej dochodzi. Gdzieś poniżej −6 dB odbiornik zaczyna gubić ramki.
2. **Prostokąt czy łagodne przejście.** Zmień kształt przejścia i patrz na widmo. Przy prostokącie energia rozlewa się w listki boczne, przy podniesionym cosinusie mieści się w węższym paśmie.
3. **Faza i Doppler.** Przy modulacji fazowej krzywa Lissajous to kreska, która przeskakuje między przekątnymi. Wyłącz pętlę fazową: figura zacznie się obracać, a odbiornik przestanie rozumieć bity.
4. **Nośna bez ramek.** Zaznacz „nadawaj samą nośną”. Sygnał jest, ramek nie ma.
5. **Awaria z listopada 2026.** Ustaw tolerancję na 0 i przestaw bit w słowie synchronizacji. Wyślij RESET FDS: polecenie leci „dobę” w jedną stronę (tu 3 sekundy) i nic nie daje, bo zły bit siedzi w pamięci. Pomaga dopiero wpisanie wzorcowego wektora stanu. Ten sam przypadek w emulatorze: `scenarios/01_nov2026_state_vector.txt`.
6. **Tolerancja.** Suwak mówi, ile bitów słowa synchronizacji może się nie zgadzać (odległość Hamminga). Większa tolerancja wybacza szum i przestawione bity, ale łatwiej wtedy o fałszywy alarm. W emulatorze to samo pokazuje `scenarios/03_noise_and_hamming.txt`.
7. **Polskie litery.** „Ż” w UTF-8 zajmuje dwa bajty, więc w 12 bajtach ramki zmieści się mniej znaków niż „Z”.

## Uproszczenia

Na jeden bit przypadają tu 4 okresy nośnej. Prawdziwy Voyager nadaje w paśmie X (ok. 8,4 GHz), dane moduluje na podnośnej i chroni kodem splotowym, którego tu nie ma. Słowo synchronizacji 0x1ACFFC1D jest umowne (to znacznik z protokołów CCSDS, ten sam co w emulatorze), prawdziwy wzorzec Voyagera jest inny. Pętla fazowa i kształtowanie impulsów są mocno uproszczone. To model dydaktyczny.

## English

A single-page, dependency-free browser toy that shows what happens to FDS telemetry after it leaves the spacecraft: bits on a carrier (amplitude, frequency or phase modulation), a noisy channel with Doppler shift, a Lissajous view of a phase-locked loop, a spectrum, and a ground receiver hunting for the frame sync word. Try "carrier only" or flip a bit in the sync word to reproduce November 2026's "carrier but no frames". The interface is in Polish. Open `index.html` locally or visit the live page above.
