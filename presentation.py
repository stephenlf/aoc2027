# /// script
# dependencies = ["marimo"]
# requires-python = ">=3.14"
# ///

import marimo

__generated_with = "0.26.1"
app = marimo.App(width="medium")


@app.cell
def _():
    import marimo as mo

    return (mo,)


@app.cell(hide_code=True)
def _(mo):
    mo.md(r"""
    # Hyperoptimal Printer

    Optimizing [[AoC 2026 Day 4 Part 1] Perilous Pier](https://adventofcode.com/2026/day/4) in C.
    """)


@app.cell(hide_code=True)
def _(mo):
    mo.md(r"""
    # Why I Chose C

    Unlike every other language I've worked with, C only provides minimal abstractions over these software concepts:

    * Operating system communication (sys calls)
    * Memory layout and calling conventions
    * Pointers and references
    * Assembly
    * Hardware-specific instructions

    High-level programming languages are often so far removed from these ideas that you never really know what instructions your CPU receives or how laid out in your RAM.
    """)


@app.cell(hide_code=True)
def _(mo):
    mo.md(r"""
    # The Problem

    https://adventofcode.com/2026/day/4
    """)


@app.cell(hide_code=True)
def _(mo):
    mo.md(r"""
    # Setup: Building a Benchmarking Framework
    """)


@app.cell(hide_code=True)
def _(mo):
    mo.md(rf"""
    # Solution 1: Naive

    {
        mo.md('''
    ## Key Insights

    1. I don't have to know exactly what the instruction set **is**. I just need to know **how long it is.**
    2. If a sequence of equally-spaced characters in a barcode consists of '?' and/or exactly one other character, then that sequence can be described with one instruction.
        ''').callout(kind="info")
    }



    ## Algorithm

    1. Start with an `instruction_length` of 1.
    2. For all `offsets` `0` to `instruction_length - 1`:
      - 

    ```c

    ```
    """)


@app.cell(hide_code=True)
def _(mo):
    mo.md(r"""
    <img src="https://i.imgflip.com/b921q4.jpg" title="Wait, it's all buffers?"/>
    """)


@app.cell(hide_code=True)
def _(mo):
    mo.md(r"""
    # Happy Surprises

    Working with C was unexpectedly pleasant in a few ways:

    1. The `gcc` compiler will tell you how to optimize your code.
    2. Pointer arithmetic was exactly as hard as array indexing.
    3. Working with static buffers can get you super far (I only `malloc` twice in this entire repository).
    4. Because I had to make a concious decision about every allocation, copy, and dereference, I was constantly aware of my code's impact on performance. There was no framework or runtime to hide behind.
    5. Even in C, performance was based more on measurements and heuristics than on an end-to-end understanding of compiled output
    """)


@app.cell(hide_code=True)
def _(mo):
    mo.md(r"""
    # Additional Resources

    [Nic Barker's](https://www.youtube.com/@nicbarkeragain) series on C, where I learned to keep it simple.
    """)


if __name__ == "__main__":
    app.run()
