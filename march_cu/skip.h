/*
   Skip list for cube-and-conquer: a set of already-handled cubes (decision
   paths). Any branch whose decision path starts with one of these cubes is
   not lookahead'ed, split, or emitted.
*/

#ifndef SKIP_H
#define SKIP_H

extern int skip_active;     /* non-zero once a skip file has been loaded */
extern int skip_nr_loaded;  /* number of cubes read from the skip file    */
extern long long skip_nr_hits; /* number of branches pruned during cubing */

/* Parse "a l1 l2 ... 0" lines from <fname>; other lines are ignored. */
void skip_load (const char *fname);

/* Returns 1 if some skip cube is a prefix of path[0..len-1]. */
int  skip_match (const int *path, int len);

void skip_dispose ();

/* Deterministic ranks (-D): the preselection heuristic reads the global Rank[]
   array left behind by the *previously visited* node, so a right child normally
   sees ranks from the last lookahead inside its left sibling's subtree. That
   makes the branching choice depend on what was explored before it, which a
   skip list changes. With -D the parent's ranks are restored before the right
   branch, so the branching at a node depends only on its decision path. */
extern int det_rank;
/* Also in -D mode: the order of freevarsArray depends on the history of
   fixings (backtracking restores the set, not the order), and the lookahead
   sums floats in that order, so it is sorted into a canonical order at every
   node. */
void canonicalize_freevars ();
void rank_save    (int d);
void rank_restore (int d);

#endif
