Cube-and-Conquer with Skipping
===========================

This is a repository for the march_cu look-ahead cube solver, which splits a
SAT instance into cubes for use in Cube-and-Conquer. This fork is purely focused on march_cu modification, with SAT Solvers and others removed.

This repository is a fork of Marijn Heule's excellent CnC repo, reduced to march_cu, with a few upgrades added by Curtis Bright and later changes by Mohammed Al-Anezi:

* Fixes segmentation faults occurring after memory reallocation in march.
* Adds an option to march to specify the maximum variable index M to use in the cubes (`-m M`).
* Adds an option to march to stop cubing after N free variables have been eliminated from each cube (`-r N`).
* Fixes the `-cnf` option in march that was previously non-functional.
* Adds an option to march to skip branches already covered by cubes listed in a file (`-k FILE`, in the same `a l1 l2 ... 0` format that march emits). Skipped branches are not looked ahead on, split, or emitted.
* Adds an option to march for deterministic branching (`-D`), intended for use with `-k`. See the note on `-k` below.

Installation
============

Build the code using: ./build.sh

This command will compile the cube solver march_cu.

Cleaning up the repository can simply be done by: ./build.sh clean

Usage
=====

Generate cubes for a benchmark in the DIMACS format with:

./march_cu/march_cu FILE -o CUBES

Parameters
==========

The cubing can be controlled by the commandline parameters of march:
```
c march_cu help
c USAGE: ./march_cu <input-file> [options]

   where input may be in (uncompressed) DIMACS.

c OPTIONS:

   -h            prints this help message
   -p            plain / no cube mode
   -d <int>      set a static cutoff depth (default:    0, dynamic depth)
   -n <int>      set a static cutoff vars  (default:    0, dynamic depth)
   -r <int>      # of free vars to remove  (default:    0, dynamic depth)
   -e <float>    set a down exponent       (default: 0.30,   fast cubing)
   -f <float>    set a down fraction       (default: 0.02,   fast cubing)
   -m <int>      max variable to cube with (default:    0,      no limit)
   -l <int>      limit the number of cubes (default:    0,      no limit)
   -k <file>     skip branches whose cube is listed in <file> ("a l1 l2 .. 0" lines)
   -D            deterministic ranks: branching depends only on the path (use with -k)
   -s <int>      seed for heuristics       (default:    0,     no random)
   -#            #SAT preprocessing only

c NOTE ON -k:

   Skipped cubes plus the newly emitted cubes always cover the whole search space. 
   Without -D, the emitted cubes may differ from those of a full run minus the
   skipped cubes: march's lookahead keeps state between nodes, so skipping a
   subtree can change later branching choices (which can only cause overlap with
   skipped cubes). -D saves, restores and sorts that state per node, so branching 
   depends only on the path; tests result show it matched a full run minus the
   skipped cubes exactly, at ~2x run time. This needs a static cutoff (-d, -n or -r); 
   default dynamic cutoff adapts to cubes already seen, so skipping changes them.

c OPTIONAL LOOKAHEAD TECHNIQUES (option will negate the default):

   -gah          global autarky heuristic  (default: on)
   -imp          add both implications     (default: on)
   -wfr          add windfall resolvents   (default: on)

c OUTPUT OPTIONS:

   -o <file>     emit the cubes to <file>  (default: /tmp/cubes.icnf)
   -q            turn on quiet mode        (set default output to stdout)
   -cnf          add the cnf to the cubes

c MAGIC CONSTANTS:

   -bin <float>  binary clause weight      (default:  25.00)
   -dec <float>  size exponential decay    (default:   0.50)
   -min <float>  minimum heuristic value   (default:   8.00)
   -max <float>  maximum heuristic value   (default: 550.00)
   -sli <int>    singlelook iterations     (default:      9)
   -dli <int>    doublelook iterations     (default:      2)
```
