/*
 * Page Replacement Algorithm Visualizer
 * Algorithms: FIFO, LRU, Optimal
 * Shows: step-by-step frames, page faults, hit ratio, comparison
 * Build: make      Run: ./pagevis
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define MAX_REF    100
#define MAX_FRAMES 10
#define COLS_PER_ROW 15

/* ANSI colors */
#define RESET   "\033[0m"
#define BOLD    "\033[1m"
#define RED     "\033[1;31m"
#define GREEN   "\033[1;32m"
#define YELLOW  "\033[1;33m"
#define BLUE    "\033[1;34m"
#define MAGENTA "\033[1;35m"
#define CYAN    "\033[1;36m"
#define DIM     "\033[2m"

typedef enum { FIFO = 0, LRU = 1, OPT = 2 } Algo;
static const char *ALGO_NAME[] = { "FIFO", "LRU", "Optimal" };

typedef struct {
    int frames[MAX_REF][MAX_FRAMES]; /* frame contents after each step   */
    int fault[MAX_REF];              /* 1 = page fault, 0 = hit          */
    int slot[MAX_REF];               /* frame index touched at this step */
    int victim[MAX_REF];             /* evicted page, -1 if none         */
    int faults, hits;
} Sim;

/* Global state */
static int ref[MAX_REF];
static int n = 0;          /* length of reference string */
static int nframes = 3;
static int mode = 1;       /* 1 = press Enter, 2 = auto delay, 3 = instant */
static int delay_ms = 800;

/* ---------------- helpers ---------------- */
static void clear_screen(void) { printf("\033[H\033[J"); }

static void wait_enter(const char *msg) {
    char buf[64];
    printf("%s", msg);
    fflush(stdout);
    if (!fgets(buf, sizeof buf, stdin)) exit(0);
}

static int read_int(const char *prompt, int lo, int hi) {
    char buf[64];
    int v;
    while (1) {
        printf("%s", prompt);        fflush(stdout);
        if (!fgets(buf, sizeof buf, stdin)) exit(0);
        if (sscanf(buf, "%d", &v) == 1 && v >= lo && v <= hi) return v;
        printf(RED "  Invalid input. Enter a number from %d to %d.\n" RESET, lo, hi);
    }
}

static void load_default(void) {
    int d[] = {7,0,1,2,0,3,0,4,2,3,0,3,2,1,2,0,1,7,0,1};
    n = sizeof d / sizeof d[0];
    memcpy(ref, d, sizeof d);
}

static void enter_reference(void) {
    char line[1024];
    int count = 0;
    printf("Enter pages (0-99) separated by spaces, max %d.\n", MAX_REF);
    printf("Example: 7 0 1 2 0 3 0 4 2 3 0 3 2\n> ");
    fflush(stdout);
    if (!fgets(line, sizeof line, stdin)) return;
    char *p = line, *end;
    int tmp[MAX_REF];
    while (count < MAX_REF) {
        long v = strtol(p, &end, 10);
        if (end == p) break;
        if (v < 0 || v > 99) {
            printf(RED "Page %ld is out of range (0-99). Cancelled.\n" RESET, v);
            return;
        }
        tmp[count++] = (int)v;
        p = end;
    }
    if (count == 0) { printf(RED "No valid pages entered.\n" RESET); return; }
    memcpy(ref, tmp, count * sizeof(int));
    n = count;
    printf(GREEN "Reference string saved (%d pages).\n" RESET, n);
}

static void generate_random(void) {
    int len = read_int("Length of reference string (5-100): ", 5, MAX_REF);
    int range = read_int("Page numbers from 0 to (1-99): ", 1, 99);
    srand((unsigned)time(NULL));
    for (int i = 0; i < len; i++) ref[i] = rand() % (range + 1);
    n = len;
    printf(GREEN "Random reference string generated.\n" RESET);
}

static void print_ref_string(void) {
    printf(CYAN "Reference string (%d pages): " RESET, n);
    for (int i = 0; i < n; i++) printf("%d ", ref[i]);
    printf("\n" CYAN "Frames: " RESET "%d\n\n", nframes);
}

/* ---------------- core simulation ---------------- */
static void simulate(Algo a, int nf, const int *r, int len, Sim *s) {
    int fr[MAX_FRAMES], lastUsed[MAX_FRAMES];
    int fifo_ptr = 0;
    for (int i = 0; i < nf; i++) { fr[i] = -1; lastUsed[i] = -1; }
    s->faults = s->hits = 0;

    for (int t = 0; t < len; t++) {
        int p = r[t], pos = -1;
        for (int i = 0; i < nf; i++) if (fr[i] == p) { pos = i; break; }
        s->victim[t] = -1;

        if (pos >= 0) {                       /* HIT */
            s->hits++;
            s->fault[t] = 0;
            s->slot[t] = pos;
            lastUsed[pos] = t;
        } else {                              /* PAGE FAULT */
            s->faults++;
            s->fault[t] = 1;
            int target = -1;
            for (int i = 0; i < nf; i++) if (fr[i] == -1) { target = i; break; }

            if (target == -1) {               /* no free frame: choose victim */
                if (a == FIFO) {
                    target = fifo_ptr;
                    fifo_ptr = (fifo_ptr + 1) % nf;
                } else if (a == LRU) {
                    int oldest = lastUsed[0]; target = 0;
                    for (int i = 1; i < nf; i++)
                        if (lastUsed[i] < oldest) { oldest = lastUsed[i]; target = i; }
                } else {                      /* Optimal */
                    int farthest = -1;
                    for (int i = 0; i < nf; i++) {
                        int next = len + 1;   /* never used again */
                        for (int k = t + 1; k < len; k++)
                            if (r[k] == fr[i]) { next = k; break; }
                        if (next > farthest) { farthest = next; target = i; }
                    }
                }
                s->victim[t] = fr[target];
            }
            fr[target] = p;
            lastUsed[target] = t;
            s->slot[t] = target;
        }
        for (int i = 0; i < nf; i++) s->frames[t][i] = fr[i];
    }
}

/* ---------------- visualization ---------------- */
static void print_step(const Sim *s, int t, int nf, int step_no) {
    printf(BOLD "Step %2d" RESET "  Request page " YELLOW "%2d" RESET "   Frames: ",
           step_no, ref[t]);
    for (int f = 0; f < nf; f++) {
        int v = s->frames[t][f];
        const char *col = (f == s->slot[t]) ? (s->fault[t] ? RED : GREEN) : RESET;
        if (v < 0) printf("[ - ]");
        else       printf("[%s%2d" RESET " ]", col, v);
        printf(" ");
    }
    if (s->fault[t]) {
        if (s->victim[t] >= 0)
            printf(RED "  PAGE FAULT" RESET " -> page %d evicted, page %d loaded into frame %d",
                   s->victim[t], ref[t], s->slot[t] + 1);
        else
            printf(RED "  PAGE FAULT" RESET " -> page %d loaded into empty frame %d",
                   ref[t], s->slot[t] + 1);
    } else {
        printf(GREEN "  HIT" RESET " -> page %d already in frame %d", ref[t], s->slot[t] + 1);
    }
    printf("\n");
}

static void print_table(const Sim *s, int nf) {
    printf("\n" BOLD "Complete table (" RED "red" RESET BOLD " = fault/new page, "
           GREEN "green" RESET BOLD " = hit)" RESET "\n");
    for (int st = 0; st < n; st += COLS_PER_ROW) {
        int en = st + COLS_PER_ROW < n ? st + COLS_PER_ROW : n;
        printf("\n");
        printf("Ref    |");
        for (int t = st; t < en; t++) printf(" " YELLOW "%2d" RESET " ", ref[t]);
        printf("\n-------+");
        for (int t = st; t < en; t++) printf("----");
        printf("\n");
        for (int f = 0; f < nf; f++) {
            printf("Frame %d|", f + 1);
            for (int t = st; t < en; t++) {
                int v = s->frames[t][f];
                if (v < 0) printf("  - ");
                else {
                    const char *col = (f == s->slot[t]) ? (s->fault[t] ? RED : GREEN) : RESET;
                    printf(" %s%2d" RESET " ", col, v);
                }
            }
            printf("\n");
        }
        printf("-------+");
        for (int t = st; t < en; t++) printf("----");
        printf("\nStatus |");
        for (int t = st; t < en; t++)
            printf(s->fault[t] ? " " RED "F" RESET "  " : " " GREEN "H" RESET "  ");
        printf("\nEvicted|");
        for (int t = st; t < en; t++) {
            if (s->victim[t] >= 0) printf(" " MAGENTA "%2d" RESET " ", s->victim[t]);
            else printf("  . ");
        }
        printf("\n");
    }
}

static void print_bar(const char *label, double pct, const char *color) {
    int len = (int)(pct / 2.0 + 0.5);   /* 50 chars = 100% */
    printf("  %-8s %s", label, color);
    for (int i = 0; i < len; i++) printf("█");
    printf(RESET " %.1f%%\n", pct);
}

static void print_stats(const Sim *s, Algo a) {
    double hr = 100.0 * s->hits / n, fr = 100.0 * s->faults / n;
    printf("\n" BOLD "===== RESULT: %s =====" RESET "\n", ALGO_NAME[a]);
    printf("  Total references : %d\n", n);
    printf("  Page faults      : " RED "%d" RESET "\n", s->faults);
    printf("  Page hits        : " GREEN "%d" RESET "\n", s->hits);
    printf("  Hit ratio        : " GREEN "%.2f%%" RESET "  (%d/%d)\n", hr, s->hits, n);
    printf("  Fault ratio      : " RED "%.2f%%" RESET "  (%d/%d)\n", fr, s->faults, n);
    print_bar("Hit",   hr, GREEN);
    print_bar("Fault", fr, RED);
}

static void explain(Algo a) {
    printf("\n" CYAN "How it works: " RESET);
    if (a == FIFO)
        printf("removes the page that has been in memory the LONGEST (oldest arrival).\n");
    else if (a == LRU)
        printf("removes the page that was used LEAST RECENTLY (looks at the past).\n");
    else
        printf("removes the page that will not be needed for the LONGEST time in the\n"
               "future (looks ahead). It is the best possible, but it is only a benchmark\n"
               "because a real OS cannot know the future.\n");
}

static void run_algorithm(Algo a) {
    if (n == 0) { printf(RED "Set a reference string first.\n" RESET); return; }
    Sim s;
    simulate(a, nframes, ref, n, &s);

    clear_screen();
    printf(BOLD BLUE "=== %s PAGE REPLACEMENT ===\n" RESET, ALGO_NAME[a]);
    explain(a);
    printf("\n");
    print_ref_string();

    for (int t = 0; t < n; t++) {
        print_step(&s, t, nframes, t + 1);
        if (mode == 1) wait_enter(DIM "   [Enter] next step..." RESET);
        else if (mode == 2) { fflush(stdout); usleep(delay_ms * 1000); }
    }
    print_table(&s, nframes);
    print_stats(&s, a);
}

static void compare_all(void) {
    if (n == 0) { printf(RED "Set a reference string first.\n" RESET); return; }
    Sim s[3];
    clear_screen();
    printf(BOLD BLUE "=== COMPARISON: FIFO vs LRU vs OPTIMAL ===\n" RESET);
    print_ref_string();
    for (int a = 0; a < 3; a++) simulate((Algo)a, nframes, ref, n, &s[a]);

    printf(BOLD "%-10s %8s %8s %12s %12s\n" RESET,
           "Algorithm", "Faults", "Hits", "Hit ratio", "Fault ratio");
    printf("-------------------------------------------------------\n");
    for (int a = 0; a < 3; a++)
        printf("%-10s %8d %8d %11.2f%% %11.2f%%\n", ALGO_NAME[a], s[a].faults,
               s[a].hits, 100.0 * s[a].hits / n, 100.0 * s[a].faults / n);

    printf("\n" BOLD "Hit ratio chart (longer = better)\n" RESET);
    const char *cols[] = { YELLOW, CYAN, GREEN };
    for (int a = 0; a < 3; a++) print_bar(ALGO_NAME[a], 100.0 * s[a].hits / n, cols[a]);

    printf("\n" BOLD "Page faults chart (shorter = better)\n" RESET);
    for (int a = 0; a < 3; a++) print_bar(ALGO_NAME[a], 100.0 * s[a].faults / n, RED);

    int best = 0;
    for (int a = 1; a < 3; a++) if (s[a].faults < s[best].faults) best = a;
    printf("\n" GREEN "Best for this input: %s (%d faults)" RESET "\n",
           ALGO_NAME[best], s[best].faults);
    printf(DIM "Note: Optimal is always the lowest; LRU is usually close to it; "
               "FIFO is often the worst.\n" RESET);
}

static void belady_demo(void) {
    int d[] = {1,2,3,4,1,2,5,1,2,3,4,5};
    int len = sizeof d / sizeof d[0];
    Sim a, b;
    simulate(FIFO, 3, d, len, &a);
    simulate(FIFO, 4, d, len, &b);
    clear_screen();
    printf(BOLD BLUE "=== BELADY'S ANOMALY DEMO (FIFO) ===\n" RESET);
    printf("Reference string: 1 2 3 4 1 2 5 1 2 3 4 5\n\n");
    printf("  FIFO with 3 frames : " RED "%d page faults" RESET "\n", a.faults);
    printf("  FIFO with 4 frames : " RED "%d page faults" RESET "\n\n", b.faults);
    if (b.faults > a.faults)
        printf(YELLOW "More frames gave MORE faults! This is Belady's anomaly.\n" RESET);
    Sim l3, l4;
    simulate(LRU, 3, d, len, &l3);
    simulate(LRU, 4, d, len, &l4);
    printf("\n  LRU  with 3 frames : %d faults\n  LRU  with 4 frames : %d faults\n",
           l3.faults, l4.faults);
    printf(GREEN "LRU and Optimal never show this anomaly (they are stack algorithms).\n" RESET);
}

/* ---------------- menu ---------------- */
static void menu(void) {
    printf("\n" BOLD BLUE "╔══════════════════════════════════════════════╗\n"
           "║   PAGE REPLACEMENT ALGORITHM VISUALIZER      ║\n"
           "╚══════════════════════════════════════════════╝\n" RESET);
    print_ref_string();
    printf(" 1. Enter reference string manually\n"
           " 2. Generate random reference string\n"
           " 3. Load sample reference string\n"
           " 4. Set number of frames (now %d)\n"
           " 5. Run FIFO\n"
           " 6. Run LRU\n"
           " 7. Run Optimal\n"
           " 8. Compare all three\n"
           " 9. Belady's anomaly demo\n"
           "10. Visualization mode (now: %s)\n"
           " 0. Exit\n\n",
           nframes, mode == 1 ? "press Enter per step" :
                    mode == 2 ? "auto animation" : "instant");
}

int main(void) {
    load_default();
    int choice;
    do {
        clear_screen();
        menu();
        choice = read_int("Choose option: ", 0, 10);
        switch (choice) {
            case 1: enter_reference(); break;
            case 2: generate_random(); break;
            case 3: load_default(); printf(GREEN "Sample loaded.\n" RESET); break;
            case 4: nframes = read_int("Number of frames (1-10): ", 1, MAX_FRAMES); break;
            case 5: run_algorithm(FIFO); break;
            case 6: run_algorithm(LRU); break;
            case 7: run_algorithm(OPT); break;
            case 8: compare_all(); break;
            case 9: belady_demo(); break;
            case 10:
                mode = read_int("1 = press Enter per step, 2 = auto animation, 3 = instant: ", 1, 3);
                if (mode == 2) delay_ms = read_int("Delay per step in ms (100-3000): ", 100, 3000);
                break;
        }
        if (choice != 0) wait_enter("\nPress Enter to return to the menu...");
    } while (choice != 0);
    printf("Goodbye!\n");
    return 0;
}
