# Schelling’s Segregation Model 

This repository contains a C implementation of Schelling’s Segregation Model, completed as an individual assignment for Computer Organization class.

The program simulates how large-scale segregation patterns can emerge from simple local preferences. Agents occupy a 2D grid and repeatedly evaluate their satisfaction based on neighboring agents. Dissatisfied agents relocate according to a deterministic rule until all agents are satisfied or a maximum number of iterations is reached.

## Features

- Dynamic, heap-allocated 2D grid stored in row-major order
- Defensive parsing of configuration files using fscanf
- Explicit memory management (malloc / free)
- Neighborhood-based satisfaction computation
- Deterministic agent movement in row-major order
- Multiple verbosity levels, including animated terminal output

## Compilation

Compile using gcc with warnings enabled:

```bash
gcc -Wall -o schelling schelling.c
```

## Usage

```bash
./schelling <config_file> <verbosity>
```

## Verbosity Levels

- 0 — run simulation with no output
- 1 — print final board state only
- 2 — animated output showing each iteration

## Configuration File Format

1. Grid dimensions (rows cols)
2. Maximum number of iterations
3. Satisfaction threshold (floating point)
4. Number of $ agents and their coordinates
5. Number of . agents and their coordinates

All other cells are initialized as empty spaces.

## Implementation Notes

- Agents consider up to 8 neighbors (Moore neighborhood)
- Vacant cells are ignored when computing satisfaction ratios
- Agents surrounded entirely by vacant cells are always satisfied
- All dissatisfied agents are identified before any movement occurs in a round
- Each agent moves at most once per iteration
- The simulation terminates early if all agents are satisfied

## Course Context

Developed for CSC 250 – Computer Organization as an individual programming assignment. `small.txt` and `large.txt` were provided with the assignment and are used as test inputs for verification.

## Academic Integrity Notice
This repository is provided for reference only. Use of this code, in whole or in part, for academic assignments or coursework is strictly prohibited. Students must complete their own work in accordance with their institution’s academic integrity policies.