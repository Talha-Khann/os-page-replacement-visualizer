# OS Page Replacement Visualizer

A terminal-based simulator written in **C** for **Ubuntu/Linux** that shows, step by step and in color, how an Operating System replaces pages in memory using **FIFO**, **LRU** and **Optimal** algorithms. It also demonstrates **Belady's anomaly**.

---

## 1. The Problem (Operating System side)

A computer's **RAM is small**, but programs are **big**. To make this work, the OS uses **virtual memory**:

- A program is divided into equal-sized pieces called **pages**.
- RAM is divided into equal-sized slots called **frames**.
- Only some pages of a program live in RAM at any time. The rest stay on disk.

When the CPU asks for a page:

| Situation | Name | Result |
|---|---|---|
| Page is already in a frame | **Page Hit** | Fast, no extra work |
| Page is not in any frame | **Page Fault** | Slow, the page must be loaded from disk |

If all frames are full and a page fault happens, the OS must **remove one page** to make room.

> **The big question: which page should be removed?**

A wrong choice removes a page that is needed again soon, which causes another page fault. Too many page faults make the whole system slow. The goal is to keep **page faults as low as possible**.

---

## 2. The Solution: Page Replacement Algorithms

An algorithm is a rule that chooses the **victim page** (the page to remove).

| Algorithm | Rule | Looks at | Pros | Cons |
|---|---|---|---|---|
| **FIFO** | Remove the page that came into memory first | Arrival order | Very simple (a queue) | May remove a page that is still in use; shows Belady's anomaly |
| **LRU** | Remove the page not used for the longest time | The past | Good in practice | Must track usage time |
| **Optimal** | Remove the page that will not be needed for the longest time | The future | Fewest faults possible | Needs future knowledge, so it is only a benchmark |

### Small example (3 frames)

Reference string: `7 0 1 2 0 3 0`

1. Pages 7, 0, 1 fill the empty frames (3 faults).
2. Page 2 arrives, frames are full. All three algorithms remove **7**.
3. Page 0 is already in memory: **hit**.
4. Page 3 arrives. Now they differ:
   - **FIFO** removes 0 (oldest arrival), even though 0 was just used.
   - **LRU** removes 1 (least recently used).
   - **Optimal** removes 1 (needed furthest in the future).
5. Page 0 is requested again: FIFO faults, LRU and Optimal hit.

### Results on the sample string (3 frames, 20 requests)

`7 0 1 2 0 3 0 4 2 3 0 3 2 1 2 0 1 7 0 1`

| Algorithm | Page Faults | Hits | Hit Ratio |
|---|---|---|---|
| FIFO | 15 | 5 | 25% |
| LRU | 12 | 8 | 40% |
| Optimal | 9 | 11 | 55% |

**Formulas**

```
Hit ratio   = (Hits / Total references) x 100
Fault ratio = (Faults / Total references) x 100
```

### Belady's anomaly

Normally, more frames mean fewer page faults. With **FIFO** this can fail.
String `1 2 3 4 1 2 5 1 2 3 4 5`:

| Algorithm | 3 frames | 4 frames |
|---|---|---|
| FIFO | 9 faults | 10 faults (more frames, more faults) |
| LRU | 10 faults | 8 faults |

LRU and Optimal are **stack algorithms**, so they never show this anomaly.

---

## 3. Features

- FIFO, LRU and Optimal implemented from scratch
- Step-by-step colorful output (red = fault, green = hit)
- Complete table: Ref, Frames, Status (F/H) and Evicted pages
- Page faults, page hits, hit ratio and fault ratio with bar charts
- Comparison of all three algorithms on the same input, with the best one highlighted
- Manual entry of your own reference string (pages 0-99, up to 100 pages)
- Random reference string generator (you choose length and page range)
- Sample reference string
- Adjustable number of frames (1 to 10)
- Belady's anomaly demo (FIFO vs LRU on 3 and 4 frames)
- Three visualization modes: press Enter per step, auto animation (adjustable delay), instant
- Input validation (invalid numbers are rejected and asked again)

---

## 4. Requirements

- Ubuntu / Linux (tested on Ubuntu in VMware)
- GCC and Make

```bash
sudo apt update
sudo apt install build-essential -y
```

## 5. Build and Run

```bash
git clone https://github.com/YOUR_USERNAME/os-page-replacement-visualizer.git
cd os-page-replacement-visualizer
make
./pagevis
```

Without make:

```bash
gcc -Wall -Wextra -O2 -o pagevis pagevis.c
./pagevis
```

Tip: maximize the terminal (at least 100 columns wide) so lines do not wrap.

## 6. Menu

```
 1. Enter reference string manually
 2. Generate random reference string
 3. Load sample reference string
 4. Set number of frames
 5. Run FIFO
 6. Run LRU
 7. Run Optimal
 8. Compare all three
 9. Belady's anomaly demo
10. Visualization mode
 0. Exit
```

| Option | What it does |
|---|---|
| 1 | Type your own pages, e.g. `7 0 1 2 0 3 0 4` |
| 2 | Program creates random pages using `rand()` seeded with `time(NULL)` |
| 3 | Loads the sample string |
| 4 | Sets frames from 1 to 10 |
| 5, 6, 7 | Run FIFO, LRU or Optimal step by step |
| 8 | Table and bar charts comparing all three |
| 9 | Shows Belady's anomaly on a fixed string |
| 10 | Choose 1 = press Enter per step, 2 = auto animation, 3 = instant |

## 7. How the Code Works

The program has three parts:

1. **Data**: `ref[]` (reference string), `n` (its length), `nframes` (number of frames).
2. **Simulation**: `simulate()` does all the calculation and stores every step in a `Sim` structure.
3. **Display**: `print_step()`, `print_table()`, `print_stats()` and `compare_all()` only show the saved results.

Logic inside `simulate()` for each requested page:

```
Is the page in a frame?
 +-- YES -> HIT (update last-used time)
 +-- NO  -> PAGE FAULT
        Is there an empty frame?
         +-- YES -> load the page there
         +-- NO  -> choose a victim:
                FIFO    -> the frame that was loaded first
                LRU     -> the frame with the oldest last-used time
                Optimal -> the page whose next use is furthest away
```

Random strings: `srand(time(NULL))` sets the seed from the system clock, and `rand() % (range + 1)` keeps each page between 0 and the chosen range.

The complete table prints 15 steps per row, so longer strings continue in the next table.

## 8. Project Structure

```
.
|-- pagevis.c    # complete source code
|-- Makefile     # build script
|-- README.md    # this file
`-- .gitignore
```

---

## 9. Learning Section for Students

### Key terms

| Term | Meaning |
|---|---|
| Virtual memory | Technique that lets programs use more memory than the physical RAM |
| Page | Fixed-size block of a program |
| Frame | Fixed-size slot in RAM that holds one page |
| Reference string | The sequence of pages the CPU requests |
| Page fault | Requested page is not in RAM |
| Hit | Requested page is already in RAM |
| Victim page | The page chosen to be removed |
| Demand paging | Pages are loaded only when they are needed |
| Belady's anomaly | More frames causing more faults (happens in FIFO) |

### Things to try

1. Load the sample string with 3 frames and run options 5, 6, 7. Compare the faults.
2. Change frames from 3 to 4, 5, 6 and use option 8. Faults should generally decrease.
3. Enter `1 2 3 4 5 6 7 8`. Every request is a fault. Why?
4. Enter `1 2 1 2 1 2`. Almost all requests are hits. Why?
5. Try 1 frame. What happens to the hit ratio?
6. Generate random strings with a small range (0 to 3) and a large range (0 to 50). Compare hits and faults.
7. Run option 9 and explain why FIFO gets worse with more frames.
8. Use option 10 to switch between step-by-step and instant mode.

### Important ideas to remember

- **Optimal** gives the minimum possible faults, but a real OS cannot see the future. It is used only as a yardstick.
- **LRU** is close to Optimal in practice and is the basis of many real systems.
- **FIFO** is simple but can remove useful pages and can show **Belady's anomaly**.
- **LRU and Optimal are stack algorithms**, so they never show Belady's anomaly.
- More frames usually mean fewer faults, but FIFO is the exception.

### Practice questions

1. What is the difference between a page and a frame?
2. What is a page fault and why is it expensive?
3. How does FIFO choose a victim? What is its main weakness?
4. Why is LRU better than FIFO in most cases?
5. Why can Optimal not be used in a real operating system?
6. How do you calculate the hit ratio?
7. What is Belady's anomaly? Which algorithms can show it?
8. Solve by hand and verify with this program: string `1 3 0 3 5 6 3`, 3 frames, for FIFO, LRU and Optimal.

### Further reading

- *Operating System Concepts* by Silberschatz, Galvin and Gagne (chapter on Virtual Memory)
- *Modern Operating Systems* by Andrew Tanenbaum (chapter on Memory Management)

---

## 10. Possible Future Improvements

- Clock (Second Chance) algorithm
- LFU algorithm
- Export results to a file
- Compare different numbers of frames in one chart

## 11. Author

Made by **TALHA kHAN** as an Operating System course project.

## 12. License

Free to use for learning and educational purposes.
