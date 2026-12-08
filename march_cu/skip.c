/*
   Skip list for cube-and-conquer (see skip.h).

   Cubes are stored in a trie keyed on the ordered sequence of decision
   literals, which is how march_cu emits them. Because the lookahead branching
   is deterministic for a given formula, a cube produced by an earlier run
   (even one using a different cutoff) is a prefix of the decision path of
   the same region of the tree in this run.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "skip.h"
#include "common.h"   /* EXIT_CODE_ERROR */

struct SkipNode {
  int lit;       /* decision literal on the edge leading into this node */
  int child;     /* first child (0 = none)                              */
  int sibling;   /* next sibling (0 = none)                             */
  int terminal;  /* a skip cube ends here                               */
};

int skip_active    = 0;
int skip_nr_loaded = 0;
long long skip_nr_hits = 0;

static struct SkipNode *nodes = NULL;
static int nodes_used = 0, nodes_size = 0;

static int new_node (int lit) {
  if (nodes_used == nodes_size) {
    nodes_size = nodes_size ? 2 * nodes_size : 1024;
    nodes = (struct SkipNode*) realloc (nodes, sizeof (struct SkipNode) * nodes_size);
    if (nodes == NULL) {
      printf ("c skip:: out of memory\n");
      exit (EXIT_CODE_ERROR); } }
  nodes[nodes_used].lit      = lit;
  nodes[nodes_used].child    = 0;
  nodes[nodes_used].sibling  = 0;
  nodes[nodes_used].terminal = 0;
  return nodes_used++; }

/* node 0 is the root (the empty cube) */
static int find_child (int node, int lit) {
  int c; for (c = nodes[node].child; c; c = nodes[c].sibling)
    if (nodes[c].lit == lit) return c;
  return 0; }

static void insert_cube (const int *lits, int len) {
  int node = 0, i;
  skip_nr_loaded++;
  for (i = 0; i < len; i++) {
    if (nodes[node].terminal) return;           /* already covered by a shorter cube */
    int c = find_child (node, lits[i]);
    if (c == 0) {
      c = new_node (lits[i]);                   /* may realloc: re-index only */
      nodes[c].sibling = nodes[node].child;
      nodes[node].child = c; }
    node = c; }
  nodes[node].terminal = 1;
  nodes[node].child    = 0; }                   /* longer cubes below are redundant */

void skip_load (const char *fname) {
  FILE *in = fopen (fname, "r");
  if (in == NULL) {
    printf ("c skip:: skip file %s could not be opened!\n", fname);
    exit (EXIT_CODE_ERROR); }

  if (nodes_used == 0) new_node (0);            /* root */

  char *line = NULL; size_t cap = 0; ssize_t n;
  int *lits = NULL, lits_size = 0;

  while ((n = getline (&line, &cap, in)) != -1) {
    char *p = line;
    while (isspace ((unsigned char) *p)) p++;
    if (*p != 'a' || !(isspace ((unsigned char) p[1]) || p[1] == '\0')) continue;
    p++;

    int len = 0, complete = 0;
    for (;;) {
      char *end;
      long v = strtol (p, &end, 10);
      if (end == p) break;                      /* no more numbers */
      p = end;
      if (v == 0) { complete = 1; break; }
      if (len == lits_size) {
        lits_size = lits_size ? 2 * lits_size : 256;
        lits = (int*) realloc (lits, sizeof (int) * lits_size); }
      lits[len++] = (int) v; }

    if (complete) insert_cube (lits, len); }   /* ignore truncated lines */

  free (lits); free (line);
  fclose (in);
  skip_active = 1; }

int skip_match (const int *path, int len) {
  int node = 0, i;
  if (nodes_used == 0) return 0;
  for (i = 0; ; i++) {
    if (nodes[node].terminal) return 1;
    if (i == len) return 0;
    node = find_child (node, path[i]);
    if (node == 0) return 0; } }

extern int *freevarsLookup;
int det_rank = 0;

static int cmp_int (const void *a, const void *b) {
  int x = *(const int*) a, y = *(const int*) b;
  return (x > y) - (x < y); }

/* Sort the active prefix of a ternary implication list (pairs) into a
   canonical order. Entries beyond the size are removed ones, restored by
   growing the size again, so they must not be touched. The order inside a
   pair is left alone (a*b == b*a exactly, so the float sums don't care). */
static void sort_ternary_list (int *t, int size) {
  int i, j;
  for (i = 1; i < size; i++) {
    int a = t[2*i], b = t[2*i+1];
    int ka = a < b ? a : b, kb = a < b ? b : a;
    for (j = i - 1; j >= 0; j--) {
      int c = t[2*j], d = t[2*j+1];
      int kc = c < d ? c : d, kd = c < d ? d : c;
      if (kc < ka || (kc == ka && kd <= kb)) break;
      t[2*(j+1)] = c; t[2*(j+1)+1] = d; }
    t[2*(j+1)] = a; t[2*(j+1)+1] = b; } }

void canonicalize_freevars () {
  int i;
  qsort (freevarsArray, freevars, sizeof (int), cmp_int);
  for (i = 0; i < freevars; i++) freevarsLookup[ freevarsArray[i] ] = i;
  if (kSAT_flag) {
    /* Long-clause occurrence lists: removal moves the last entry into the freed
       slot and restoring appends at the end, so the order depends on history.
       Everything finds clauses by value, so sorting the active entries is safe. */
    for (i = 0; i < freevars; i++) {
      int v = freevarsArray[i];
      qsort (clause_set[ v], big_occ[ v], sizeof (int), cmp_int);
      qsort (clause_set[-v], big_occ[-v], sizeof (int), cmp_int); }
    return; }
  for (i = 0; i < freevars; i++) {
    int v = freevarsArray[i];
    sort_ternary_list (TernaryImp[ v], TernaryImpSize[ v]);
    sort_ternary_list (TernaryImp[-v], TernaryImpSize[-v]); } }
/* ---- deterministic mode (-D): per-depth snapshots of cross-node scratch state ---- */

extern float *WNBCounter;
extern int   *NBCounter;

struct snap_array { void *(*base) (); size_t (*bytes) (); };

static void *b_rank  () { return Rank; }
static size_t n_rank () { return sizeof (float) * (nrofvars + 1); }
static void *b_diff  () { return _diff     - nrofvars; }
static void *b_dtmp  () { return _diff_tmp - nrofvars; }
static size_t n_diff () { return sizeof (float) * (2 * nrofvars + 1); }
static void *b_wnb   () { return WNBCounter - nrofvars; }
static void *b_nb    () { return NBCounter  - nrofvars; }
static size_t n_nb   () { return sizeof (int) * (2 * nrofvars + 1); }

static struct snap_array snaps[] = {
  { b_rank, n_rank }, { b_diff, n_diff }, { b_dtmp, n_diff },
  { b_wnb,  n_diff }, { b_nb,   n_nb   } };
#define NSNAPS ((int) (sizeof (snaps) / sizeof (snaps[0])))

static void ***snap_stack = NULL;   /* [array][depth] -> saved copy */
static float *dl_stack = NULL;
static int rank_stack_size = 0;

void rank_save (int d) {
  int a;
  if (d >= rank_stack_size) {
    int n = d + 64, i;
    if (snap_stack == NULL) snap_stack = (void***) calloc (NSNAPS, sizeof (void**));
    for (a = 0; a < NSNAPS; a++) {
      snap_stack[a] = (void**) realloc (snap_stack[a], sizeof (void*) * n);
      for (i = rank_stack_size; i < n; i++) snap_stack[a][i] = NULL; }
    dl_stack = (float*) realloc (dl_stack, sizeof (float) * n);
    rank_stack_size = n; }
  dl_stack[d] = DL_trigger;
  for (a = 0; a < NSNAPS; a++) {
    size_t bytes = snaps[a].bytes ();
    if (snap_stack[a][d] == NULL) snap_stack[a][d] = malloc (bytes);
    memcpy (snap_stack[a][d], snaps[a].base (), bytes); } }

void rank_restore (int d) {
  int a;
  for (a = 0; a < NSNAPS; a++)
    memcpy (snaps[a].base (), snap_stack[a][d], snaps[a].bytes ());
  DL_trigger = dl_stack[d]; }

void skip_dispose () {
  free (nodes); nodes = NULL; nodes_used = nodes_size = 0; skip_active = 0; }
