# Lucrose-C

A human-readable language for managing records, lists, and data.

## What is Lucrose-C?

Lucrose-C (`.lcr`) is a domain-specific language designed for everyone.

Lucrose-C lets you write structured data in plain, readable syntax.

## Features

- Simple, readable syntax
- Auto-calculation
- Terminal display
- GUI window display (`let style fancy;`)
- Dynamic width (auto or `let width N;`)
- Okaish error messages with hints

## Syntax

### Programs
```lcr
program Name
    {1} Item Name:
        (p) price;
        (c) count;
        (t) tier;
        (h) hours;
        (pri) priority;
        (note) some note;
```

### Let declarations
```lcr
let width 80;          // table width (or auto)
let style minimal;     // terminal output (Can also be left blank)
let style fancy;       // GUI window
```

### Projects
```lcr
project Project Name:
    line one of description
    line two of description
```

### SN items
```lcr
SN. Unnumbered Item:
    (p) 100;
```

## Building

```bash
git clone https://github.com/CrowCrow611/Lucrose-C
cd lucrose-c
make
```

### Dependencies
- GCC
- SDL2 (`libsdl2-dev`)
- SDL2_ttf (`libsdl2-ttf-dev`)

## Running

```bash
./lcr yourfile.lcr
```
