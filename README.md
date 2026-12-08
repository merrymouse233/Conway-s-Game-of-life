# Conway's Game  of life
#### Video Demo:  <URL HERE>
#### Description:A high-performance C++ desktop implementation of Conway's Game of Life using SFML.


My project is based on the classic Conway's Game of Life. 

The SFML window initialization, Makefile configuration, and English documentation polishing were completed with the guidance of an AI assistant (Gemini 4 Neon). However, the core Game of Life iteration logic, 1D memory mapping, and bit-level boundary checks are entirely my own implementation.

**Core Architecture & Optimization**

Our ultimate goal is to build an engine that accepts a matrix, computes the next generation based on Conway's rules, and outputs the updated state. To achieve this while meeting CS50's requirements and pushing the limits of execution speed, we introduced several extreme optimizations inspired by CSAPP.

**1. Bit-packing for Memory Efficiency**

To drastically reduce memory footprint, we pack 64 cells into a single 64-bit `long long` integer.

- **Reading state:** We use a bitmask with the bitwise `AND` (`&`) operator to check if a specific cell is alive.
- **Writing state:** Once the next generation is computed, we use bitwise `OR` (`|`) with a `1` to resurrect a cell, and bitwise `AND` with a negated mask (`& ~mask`) to kill a cell.

Through this bit-level manipulation, a massive 10,000 x 10,000 grid consumes only about 15MB of memory.

**2. 1D Array for Maximum Cache Hit Rate**

To maximize CPU cache hit rates (spatial locality), we abandoned the traditional 2D matrix structure. Instead, we flatten the grid into a continuous 1-dimensional array. We map 2D coordinates to a 1D index using an elegant and simple formula: `(y * COLS + x)`.

**3. Bitwise Operations to Bypass ALU Bottlenecks**

Hardware division and modulo operations consume excessive CPU clock cycles. To locate a specific cell within our flattened `long long` array, we replaced them entirely with bitwise operations:

- **Replacing Division:** Since we pack 64 ($2^6$) cells per integer, we replace `index / 64` with a right bit-shift `index >> 6` to locate the target `long long` block.
- **Replacing Modulo:** To find the exact bit offset within that block, we replace `index % 64` with a bitwise AND `index & 63`. You can think of `& 63` as a physical filter—it strictly blocks higher bits and only allows remainders less than 64 to pass through.

**4. Active Bounding Box for CPU Cycle Reduction**

Iterating over a 10,000 x 10,000 grid requires 100 million loop cycles per frame. To prevent the CPU from idling on empty space, we implemented an Active Bounding Box (Dirty Rectangles) algorithm. By continuously tracking the minimum and maximum `x` and `y` coordinates of all living cells, the engine dynamically restricts the 3x3 neighbor checks exclusively to the active region (plus a 1-cell expansion for reproduction). This bypasses millions of dead cells, drastically slashing the CPU workload by over 99%.