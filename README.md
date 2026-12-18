# fds-sim

*A toy Voyager-style Flight Data Subsystem: an emulator, an assembler and a ground station in plain C.*

[Polska wersja: README.pl.md](README.pl.md)

In November 2026 Voyager 1, one light-day from Earth, kept sending its carrier but no data: a few settings in the memory of its Flight Data Subsystem (FDS), the "state vectors", had gone wrong. In 2023/24 a single dead memory chip took out 256 words of FDS code and engineers had to move the code around it, patching every address by hand.

`fds-sim` lets you break and fix a computer like that on your laptop.

## See it and try it in the browser

This project was built for a series of posts about Voyager on my blog TechSimplified by Bart. It shows two real spacecraft failures from the inside and lets you trigger and fix them yourself. There are two pages, both with nothing to install (interfaces in Polish, console output in English):

- **[fds-sim console](https://bartekel.github.io/fds-sim/konsola.html): the computer on board.** The same C emulator as in this repository, compiled to WebAssembly. Buttons replay the scenarios: a bad bit in the state vector (November 2026), a dead memory chip and code relocation (2023/24), a noisy channel. Then break things yourself: `flip`, `diff`, `poke`, `relocate`.
- **[Link simulator](https://bartekel.github.io/fds-sim/): a frame's way to Earth.** Carrier, modulation (amplitude, frequency, phase), noise, Doppler, a Lissajous figure, a spectrum and a receiver hunting for the sync word. It shows what "carrier but no frames" actually means. A separate JavaScript page, independent of the emulator.

![Scenario 01: one flipped bit in the state vector, carrier without frames, and the fix](docs/fds-sim-scenariusz-01.gif)

The same as a video, with interstellar plasma sounds recorded by Voyager 1 in the background: [YouTube](https://youtu.be/pSxEyQg49ec). Guides for both pages are in [`docs/`](docs/); `make web` rebuilds the console (see [`web/build.py`](web/build.py)).

> **This is a teaching model, not the real FDS.** The real FDS instruction set and flight software are not public. Only the proportions and constraints are borrowed: 16-bit words, 8K words of memory in two banks, only the lower 4K directly addressable, "registers" kept in ordinary RAM, a small instruction set, a fixed time slot for DMA in every instruction. Everything else is invented.

## Why this exists

I teach labs in introductory computer science and programming at Poznan University of Technology (Politechnika Poznańska). Students add numbers in two's complement, convert to hex, build adders from logic gates and write their first programs in assembly and C. Every year someone asks the same question: why do I need this if the compiler does it for me? Many are also surprised that every processor has its own instruction set.

Voyager is the best answer I know. When a memory chip died in 2024, the engineers had no simulator and no new compiler. They had yellowed printouts, a list of addresses and exactly the knowledge from those labs: what a word, an address, a jump and a pointer are, and why every one of them must be patched when code moves. In November 2026 one bad bit in memory was enough to make the probe send a carrier with nothing on it.

I care a lot about building bridges to my students' world. They arrive with phones, games and chatbots that write code for them, so a whiteboard full of ones and zeros can look like a museum to them. I don't want to give up on the fundamentals because of that, or water them down into a fairy tale. I'd rather hand them a good story and something they can break and fix themselves. To cross that bridge, though, they still need to understand bits, addresses and what the processor actually executes.

The series on my blog [TechSimplified by Bart](https://techsimplifiedbybart.substack.com/) (in Polish):

1. ["J23 znowu nadaje"](https://techsimplifiedbybart.substack.com/p/j23-znowu-nadaje) (roughly "J23 is transmitting again", a nod to a Polish 1960s spy series): an essay on the November 2026 outage and the people who fixed it.
2. ["4/0, czyli o brakach w pamięci Voyagera"](https://techsimplifiedbybart.substack.com/p/40-czyli-o-brakach-w-pamieci-voyagera) ("4/0, or Voyager running out of memory"): the spacecraft's computers and memory, and the 2024 code relocation. The fds-sim console was built for it.
3. A post on the signal (in the works): carrier, modulation and frames. The link simulator was built for it.

I also wrote all this for fun, as an excuse to get back to C after many years.

The same as a video, with interstellar plasma sounds recorded by Voyager 1 in the background: [YouTube](https://youtu.be/pSxEyQg49ec).

## Build and run

```sh
make          # builds fdsasm, fds-sim and prog/fds.img
make test     # runs all scenarios and checks the link recovers
./fds-sim prog/fds.img                                   # interactive console
./fds-sim prog/fds.img scenarios/01_nov2026_state_vector.txt
```

Only a C99 compiler is needed.

## What is inside

| File | What it does |
|---|---|
| `src/isa.h` | the instruction set (16 opcodes) |
| `src/asm.c` | two-pass assembler, writes a memory image **and a relocation table** |
| `src/cpu.c` | the emulator: fetch, decode, execute, watchdog, dead memory chips |
| `src/ground.c` | noisy channel + receiver that searches for the frame sync marker |
| `src/main.c` | "mission control" console: run, dump, diff, flip, deadchip, relocate... |
| `prog/fds.asm` | the flight program: builds telemetry frames from a "sensor" |
| `scenarios/*.txt` | scripted failures and recoveries |

## Scenarios

1. **`01_nov2026_state_vector`**: one bit of the sync marker stored in the state vector flips. Carrier yes, frames no. A plain reset does not help, because RAM keeps the bad value. `diff` against the reference image finds it, `fixsv` + `reset` fixes it.
2. **`02_2024_dead_chip`**: 256 words of code die. The CPU crashes, the watchdog resets it, it crashes again. `relocate` moves the code to free memory, using the relocation table to patch every jump, call and pointer.
3. **`03_noise_and_hamming`**: a noisy channel. A receiver that wants a perfect 32-bit sync marker loses frames; allowing a few mismatching bits (Hamming distance) keeps the lock. Checksums show that sync is not error correction.

## The machine

**Memory map**

| Address | Content |
|---|---|
| `0x000` | reset vector (`JMP start`) |
| `0x001..0x07F` | special registers (RAM) |
| `0x080..0x08F` | state vector: sync marker, samples per frame |
| `0x100..` | flight code and variables |
| `0x1000..0x1FFF` | upper bank: sample buffer, reachable only via pointers |

**Instruction word:** `[opcode:4][operand:12]`

| Op | Mnemonic | Meaning |
|---|---|---|
| 0 | `HLT` | stop |
| 1-6 | `LDA STA ADD SUB AND XOR a` | accumulator and memory at `a` |
| 7 | `LDI k` | A = k |
| 8-A | `JMP JZ JNZ a` | jumps |
| B | `JSR a` | M[a] = return address, PC = a+1 (as on the PDP-8) |
| C | `JMI a` | PC = M[a] (used to return) |
| D, E | `LDX STX a` | through a pointer stored at `a`: the only way to the upper bank |
| F | `IN n OUT WAIT SHL n SHR n PET` | I/O, end of frame, shifts, watchdog |

**Telemetry frame:** sync marker (2 words), counter, 4 samples, XOR checksum. The 32-bit marker `0x1ACFFC1D` is the one used by the modern CCSDS standard, chosen because it is a well-designed pattern; Voyager used its own.

## Exercises

- Add a `NOT` or `ADC` instruction. What do you have to change in the assembler, the emulator and the disassembler?
- Write `relocate-naive`, which patches every word whose low 12 bits look like an address in the moved block. Find a program it breaks. Why does a linker need a relocation table?
- Kill a chip in the state vector instead of the code. What can still be done?
- Replace the XOR checksum with a Hamming(7,4) code and correct single-bit errors in scenario 3.
- Port the emulator to Python and compare: what did C make easier, what harder?

## Sources

- R. Ludwig, J. Taylor, *Voyager Telecommunications*, JPL DESCANSO: https://voyager.gsfc.nasa.gov/Library/DeepCommo_Chapter3--141029.pdf
- NASA, *Computers in Spaceflight*, ch. 6: https://www.nasa.gov/wp-content/uploads/static/history/computers/Ch6-2.html
- NASA Voyager blog, November and December 2026: https://science.nasa.gov/blogs/voyager/

## License

MIT, see `LICENSE`.
