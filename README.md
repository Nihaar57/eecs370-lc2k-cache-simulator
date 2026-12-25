# LC-2K Cache Simulator

An assembler, linker, and cache simulator implemented in C for EECS 370 (Introduction to Computer Organization) at the University of Michigan.

## Overview

A cache simulator made for the [LC-2K](https://eecs370.github.io/project_1_spec/#2-lc-2k-instruction-set-architecture) instruction set architecture. It features a unified set-associative instruction-data cache with LRU replacement, write-back on eviction, and an allocate-on-write policy.

## Components

| Component | Purpose |
| --- | --- |
| `assembler` | Assembles `.as` source files into `.obj` files |
| `linker` | Relocates and links object files into a single `.mc` file |
| `simulator` | Runs the `.mc` file through an LC-2K cache simulator |

## Files

| File | Description |
| --- | --- |
| `assembler.c` | Two-pass parsing of assembly language files with label handling |
| `linker.c` | Symbol table and relocation table creation and label resolution |
| `simulator.c` | Fetch-decode-execute loop that prints cache, memory, and register state and statistics |
| `cache.c` | Cache line & word lookup, LRU label updates, and dirty-bit write-backs |
| `count5_0.as` & `count5_1.as` | Example assembly language programs that execute a simple loop together |

## Build & Usage

Build with the `Makefile`. Then assemble, link, and simulate with cache parameters `<blockSizeInWords> <numberOfSets> <blocksPerSet>`. Run `make clean` to flush out produced output files. 

```bash
make assembler linker simulator
./assembler count5_0.as count5_0.obj
./assembler count5_1.as count5_1.obj
./linker count5_0.obj count5_1.obj count5.mc
# 4 = blockSize (words/line), 2 = numSets, 1 = blocksPerSet (direct-mapped here)
./simulator count5.mc 4 2 1 > count5.out
```
