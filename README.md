# underpoweredTuringMachines

A tiny, bare-metal, _blazingly fast_ 😹 Turing Machine emulator/simulator framework in C that runs on a **16-bit circular tape**. Instead of dynamic memory or an infinite tape, both the tape and the read/write head are represented as `uint16_t` integers, with x86 inline assembly rotating the head bit around.

Comes pre-loaded in the main function with the **4-State Busy Beaver** (`TMDefinitions/4StateBusyBeaver.c`) as the showcase halting machine. Also has the **PhaseShiftingInverter** in (`TMDefinitions/PhaseShiftingInverter.c`) as the showcase non-halting machine.

---

## How It Works

- **Tape:** A single `uint16_t` (16 cells, wraps around at both ends); can be initialized however.
- **Head:** A `uint16_t` one-hot bitmask (e.g., `0b0000'0000'0000'0001` points to bit 0).
- **Movement:** Uses x86 inline assembly (`rol` / `ror`) to rotate the head bit left or right, giving automatic wrap-around on the 16-bit tape:
  - `LEFT` (`'l'`) → `rol` by 1
  - `RIGHT` (`'r'`) → `ror` by 1
  - `NONE` (`'.'`) → stay in place
- **Read/Write:** Bitwise masking (`&`, `|=`, `&= ~`) reads, sets, or clears the bit pointed to by the head.
- **Halting:** Transitioning to `nextStateIndex = -1` halts the machine. A hard cap of `100000` steps prevents infinite loops from running forever.

---

## Speed & Memory Efficiency

- Speed heavily depends on the ANALYSIS and LOGSTEPS flags. Here's how they affect it (benchmarks on a 3.1GHz CPU running 100000 iterations of the Phase Shifting Inverter, compiled with `-O3`):

| Macro                           | Description                                                                                                                                                                                                                                                                                                                                                                                                                                          |
| ------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `LOGSTEPS` and `ANALYSIS`       | Both of these call printf() with different stats. This takes up a lot of clock cycles and puts the TM runtime at ~0.33 seconds, which maps to ~330000 iterations / second. 200000 I/O calls are slow :(                                                                                                                                                                                                                                              |
| either `LOGSTEPS` or `ANALYSIS` | Only one printf() call. `ANALYSIS` does some extra stuff over `LOGSTEPS` so it's a bit slower still. Runtime is around 0.11 seconds with `LOGSTEPS`, up to 0.13 seconds with `ANALYSIS`. That's ~850000 and ~740000 iterations / second, respectively.                                                                                                                                                                                               |
| Neither Flag                    | No printf() calls inside the main loop, which saves us lots of clock cycles. The full 100000 iterations take up ~0.0002 seconds (200 microseconds), so around 500 million / second and 10 clock cycles per iterarion. If, despite my safeguards, the compiler is somehow cheating the algorithm at `-O3`, I ran it with `-O0`. That yield about 0.0009 seconds (900 microseconds), 110000000 iterations / seconds and 25 clock cycles per iteration. |

- Memory-wise, most Turing Machines represented with this framework are tiny. Right now, with a 16-bit tape, the machine itself is 16 bytes. Each state adds 6 another on top. This allows everything to stays entirely in the L1 CPU cache and registers (fast!)..

## Project Structure

```text
.
├── TM.c                        # Main loop, logging, benchmarking, and analysis
├── TM.h                        # Core structs, bit/rotate macros, and step functions
└── TMDefinitions/
    └── 4StateBusyBeaver.c      # 4-State Busy Beaver state table & initial tape
    └── 4StateBusyBeaver.c      # Phase Shifting Inverter state table & initial tape
```

---

## Requirements

- **OS:** Windows (`<windows.h>` is used for `QueryPerformanceCounter` / `QueryPerformanceFrequency`, and `_countof` is used for array length).
- **Architecture:** x86 / x86-64 (inline `rol` / `ror` instructions).
- **Compiler:** GCC or Clang (e.g., MinGW-w64) with **C23** support (uses typed enums, `bool` without `<stdbool.h>`, `typeof`, binary digit separators `'`, and `%016b` in `printf`).

---

## Building & Running

`TM.c` directly `#include`s the active machine definition inside `main()`, so compile it as a single translation unit:

```bash
gcc -std=c23 -O3 TM.c -o tm.exe
./tm.exe
```

If `LOG` is enabled (default), output is written to `./TMlog.txt`.

---

## Configuration Flags

Toggle compile-time macros at the top of `TM.c`:

| Macro       | Default  | Description                                                                         |
| ----------- | -------- | ----------------------------------------------------------------------------------- |
| `LOG`       | Enabled  | Redirects `stdout` to `./TMlog.txt`.                                                |
| `BENCHMARK` | Enabled  | Measures total simulation time using Windows high-resolution performance counters.  |
| `ANALYSIS`  | Disabled | Logs iteration count, active state per step, and final per-state usage percentages. |
| `LOGSTEPS`  | Enabled  | Logs each iteration's tape and head.                                                |

---

## Defining a Custom Turing Machine

Create a `.c` file in `TMDefinitions/` defining a `TMInstance TM` (and `statesRunCounts` if using `ANALYSIS`), then swap the `#include` in `TM.c`:

```c
#include "../TM.h"

TMInstance TM = {
    .tape = 0b0000'0000'0000'0000,
    .head = 0b0000'0000'0000'0001,
    .states = (TMState[]){
        // q0:
        (TMState){
            .readOne  = {.writeBit = 1, .tapeMoveDirection = LEFT,  .nextStateIndex = 1},
            .readZero = {.writeBit = 1, .tapeMoveDirection = RIGHT, .nextStateIndex = 1}
        },
        // q1:
        (TMState){
            .readOne  = {.writeBit = 0, .tapeMoveDirection = LEFT,  .nextStateIndex = -1}, // halt
            .readZero = {.writeBit = 1, .tapeMoveDirection = NONE,  .nextStateIndex = 0}
        },
    },
    .activeStateIndex = 0
};

#ifdef ANALYSIS
// q0 starts active, so initialize its count to 1
uint64_t statesRunCounts[2] = {1, 0};
#endif
```

---

## Output Format

With `ANALYSIS`, `LOGSTEPS` and `BENCHMARK` enabled, each step prints the iteration number, active state, 16-bit tape, and 16-bit head bitmask, followed by timing, state distribution statistics and final tape / head state at halt:

```text
first iteration.
active state: q0
0000000000000000
0000000000000001

iteration count: 2
active state: q1
0000000000000001
1000000000000000
...
TM runtime: <seconds> seconds
Iterations per second: <amount>
q0 active <pct>% of the time (i.e. <count> times)
...
final tape: 0110110110110111
final head: 0000000000000001
final state: q1
...
machine halted at iteration #<n>.
```

---

## Notes & Limitations

- Because the tape is fixed at 16 bits and wraps around, machines that require more than 16 cells (or would normally diverge onto an infinite tape) will loop over the same 16 bits until they halt or hit the 100,000-iteration limit.
- `TM.h` defines `move_tape` and `process_TM_machine` directly, so it is intended to be used in a single translation unit.
- `TMlog.txt` I/O happens inside the timed loop when both `LOG` and `BENCHMARK` are enabled.
- Code snippets (like asm macros) were AI generated, but 90% of the code is human-made by me.
- Use the code however you want.

## TODO:

- Add support for all the missing standard int widths (8, 32, 64) and maybe even arbitrarily wide tapes based on user input.
- Create scripts that generate random TMs and analyze them over different tapes.
- Add I/O buffering to make the speed nerf lesser.
- Add 🐧 support.

love C ♥️
