# Conway's Game of Life

#### Video Demo: <https://youtu.be/UXdzNTv-STQ>
#### Description: A high-performance C++17 desktop implementation of Conway's Game of Life using SFML 3, capable of simulating a 10,000 × 10,000 grid at 435+ FPS.

---

## Overview

My project is a native desktop implementation of John Conway's classic cellular automaton, built from scratch in C++17 with SFML 3 for hardware-accelerated 2D rendering.

**Academic Honesty & AI Attribution:**  
The SFML window initialization, batched rendering setup, right-hand pattern browser UI, and English documentation polishing were completed with the guidance of an AI assistant (Gemini 4 Neon). However, the core Game of Life simulation engine, 1D memory mapping, bit-level manipulation, dynamic bounding-box logic, and RLE file parser are my own implementation.

---

## Key Features

- **Massive 10,000 × 10,000 Universe:** Simulates 100 million cells smoothly in real time with minimal memory overhead.
- **Interactive Pattern Library & Live Search:** Built-in dark-themed right sidebar that automatically scans the `patterns/` directory for `.rle` files, complete with a real-time search bar, blinking caret, and mouse-wheel scrolling.
- **Auto-Centered RLE Parsing:** Parses standard Run-Length Encoded (`.rle`) headers (`x` and `y` dimensions) so any selected pattern spawns dead-center in the current camera view.
- **Native File Import:** Press `I` to open the native OS file dialog (Finder on macOS / Explorer on Windows) to import external `.rle` files directly onto the canvas and archive them into `patterns/`.
- **Recessed Grid & Viewport Culling:** Renders an inset/recessed tile grid at close zoom levels and culls off-screen geometry using SFML `VertexArray` batching to keep frame times consistently locked at 60 FPS.

---

## Controls & Shortcuts

| Input / Key | Action |
| :--- | :--- |
| **Left Click (Hold / Drag)** | Draw live cells directly onto the canvas |
| **Right Click (Drag)** | Pan the camera across the 10,000 × 10,000 grid |
| **Mouse Wheel** | Zoom in / out (or scroll the pattern list when hovering over the sidebar) |
| **Click Sidebar Item** | Spawn the selected `.rle` pattern at the center of the current viewport |
| **Click Search Bar** | Filter available `.rle` patterns in real time (`Esc` or `Enter` to unfocus) |
| **`Space`** | Pause / Resume the simulation |
| **`Right Arrow` (`->`)** | Advance by exactly one generation while paused |
| **`+` / `-`** | Increase or decrease simulation speed (1 – 60 Generations Per Second) |
| **`C`** | Clear the entire grid |
| **`I`** | Import an `.rle` file via the native system file dialog |
| **`R`** | Hot-reload the `patterns/` directory |

---

## Core Architecture & Optimization

Our ultimate goal is to build an engine that accepts a matrix, computes the next generation based on Conway's rules, and outputs the updated state. To achieve this while meeting CS50's requirements and pushing the limits of execution speed, several low-level optimizations inspired by *Computer Systems: A Programmer's Perspective (CSAPP)* were implemented:

### 1. Bit-Packing for Memory Efficiency
To drastically reduce memory footprint, 64 cells are packed into a single 64-bit `long long` integer:
- **Reading state:** Uses a bitmask with the bitwise `AND` (`&`) operator to check whether a specific cell is alive.
- **Writing state:** Uses bitwise `OR` (`|`) to set a cell alive in the next generation, and bitwise `AND` with a negated mask (`& ~mask`) to clear it.

Through this bit-level representation, a massive 10,000 × 10,000 grid consumes only **~12.5 MB** of memory (compared to 100 MB+ for a naive byte array).

### 2. Flattened 1D Array for Cache Locality
To maximize CPU cache hit rates (spatial locality), traditional nested 2D vectors were replaced with a contiguous 1-dimensional `std::vector<long long>`. 2D coordinates `(x, y)` map to a 1D index via `(y * COLS + x)`, paired with double-buffered grid swapping (`std::swap`) to avoid per-frame heap allocations.

### 3. Bitwise Operations to Bypass ALU Bottlenecks
Hardware integer division and modulo instructions consume significantly more CPU clock cycles than bitwise logic. Locating a cell inside the bit-packed array replaces them entirely:
- **Replacing Division:** Since each integer packs $64 = 2^6$ cells, `index / 64` is replaced by a right bit-shift `index >> 6` to locate the target 64-bit block.
- **Replacing Modulo:** Finding the exact bit offset within that block replaces `index % 64` with `index & 63`, acting as a bitmask filter for the lower 6 bits.

### 4. Active Bounding Box for CPU Cycle Reduction
Iterating over a 10,000 × 10,000 grid requires 100 million checks per generation. To prevent the CPU from idling on empty space, the engine maintains a dynamic Active Bounding Box (`min_x`, `max_x`, `min_y`, `max_y`) around all living cells. Each generation restricts 3 × 3 neighbor evaluations exclusively to the active region (padded by 1 cell along each edge to catch potential births) and dynamically recalculates the new bounding coordinates during the same pass.

### 5. Custom RLE Pattern Parser
The parser module (`parser.hpp` / `parser.cpp`) reads standard LifeWiki `.rle` files directly into the bit-packed grid:
- Ignores `#` metadata/comment lines and parses the `x = <width>, y = <height>` header to center the pattern around the target coordinates.
- Decodes run-length prefixes (`b` for dead cells, `o` for live cells, `$` for multi-line row skips, and `!` for end-of-pattern) while updating the simulation's active bounding box on the fly.

---

## Design Trade-Offs & Reflections

### Why Active Bounding Box Instead of Spatial Skipping?
During the early design phase, I originally wanted to implement a **spatial skipping** architecture—such as partitioning the 10,000 × 10,000 universe into active chunks/tiles or maintaining a sparse active-region list—so the engine could jump completely over vast empty voids between distant clusters of cells.

However, as a relative newcomer to C++ and low-level systems programming, I quickly hit a practical wall: managing dynamic chunk lifecycles, handling cross-boundary bit-shifts at 64-bit word edges, and debugging subtle state-synchronization bugs across sparse blocks proved to be beyond my current technical reach within the project's timeframe.

Rather than forcing an over-engineered design that risked fragile edge-case bugs, I made a deliberate engineering pivot to the **Dynamic Active Bounding Box**:
- **What it achieves:** It is simple, deterministic, cache-contiguous, and avoids empty-space overhead for localized patterns (such as oscillators, spaceships, and logic circuits).
- **Known limitation:** A single global rectangle suffers when patterns spread diagonally across the map—for example, when a Gosper Glider Gun continuously fires gliders toward the corner, stretching the bounding box across thousands of mostly empty cells between the emitter and the escaping gliders. Implementing true chunk-level spatial skipping or 64-bit word-level zero-skipping (`if (word == 0) continue`) remains my primary goal for future iterations.

---

## Project Structure

```text
.
├── Makefile          # Build rules for compiling and launching via `make run`
├── main.cpp          # Entry point, SFML 3 render loop, camera controls, and file import
├── engine.hpp        # Simulation engine declarations and inline bitwise cell helpers
├── engine.cpp        # Core Game of Life transition rules and active bounding-box tracking
├── parser.hpp        # RLE pattern parser interface
├── parser.cpp        # Run-Length Encoded (.rle) file decoder
├── ui.hpp            # Pattern sidebar and inset grid renderer declarations
├── ui.cpp            # Searchable pattern library UI and VertexArray grid builder
├── patterns/         # Built-in and user-imported .rle pattern files
└── README.md         # Project documentation
```

---

## Building & Running

### Prerequisites
- A C++17-compatible compiler (`clang++` or `g++`)
- GNU `make`
- **SFML 3** (e.g., on macOS via Homebrew: `brew install sfml`)

### Compile and Launch
From the project root directory, run:

```bash
make run
```

This compiles the source files with `-O3` optimization into the `life` executable and launches the application directly. Make sure to run the binary from the project root so it can locate the `patterns/` directory.

---

## Acknowledgments

- **CS50 Staff & Community:** For the foundational computer science curriculum and project framework that inspired this implementation.
- **SFML Team:** For the Simple and Fast Multimedia Library (SFML 3) powering the hardware-accelerated 2D rendering.
- **ConwayLife.com / LifeWiki:** For maintaining the open Run-Length Encoded (`.rle`) pattern archive used to test and showcase complex cellular automata such as the Gosper Glider Gun and Turing Machine.