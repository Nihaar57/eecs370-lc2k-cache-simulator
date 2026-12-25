# LC-2K Cache Simulator

An LC-2K assembler, linker, and cache simulator implemented in C for EECS 370 (Introduction to Computer Organization) at the University of Michigan.

## Overview

The tool-chain assembles [LC-2K](https://eecs370.github.io/project_1_spec/#2-lc-2k-instruction-set-architecture) assembly files (`.as`) into object files (`.obj`), links them into a unified machine-code file (`.mc`), and executes the program through a cache simulator. 

## Components

| File | Description |
| --- | --- |
| `assembler` | Assembles `.as` source files into `.obj` files |
| `linker` | Relocates and links object files into a single `.mc` file |
| `simulator` | Runs the `.mc` file through a LC-2K cache simulator |
| `count5_0.as` & `count5_1.as` | Example assembly language programs that execute a simple loop together |


## Build & Usage

Build with the `Makefile` (C99, `-lm` for `simulator`), then assemble, link, and run with cache parameters (`<blockSizeInWords> <numberOfSets> <blocksPerSet>`).

```bash
make assembler linker simulator
./assembler count5_0.as count5_0.obj
./assembler count5_1.as count5_1.obj
./linker count5_0.obj count5_1.obj count5.mc
./simulator count5.mc 4 2 1
```
