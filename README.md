*This project has been created as part of the 42 curriculum by olpachec.*

# Codexion

## Description

**Codexion** is a multithreaded concurrency simulation written in C using POSIX threads (`pthreads`). The project models a shared workspace where $N$ coders sit around a circular table with $N$ shared USB dongles placed between adjacent coders. To compile their code, each coder must exclusively acquire both their left and right dongles, then cycle through **compiling**, **debugging**, and **refactoring** phases before their personal burnout timer expires.

The simulation supports two resource-arbitration policies per dongle via a custom min-heap priority queue:
- **FIFO (`fifo`)**: Grants access to waiting coders strictly in request arrival order.
- **EDF (`edf`)**: Earliest Deadline First — prioritizes the coder whose burnout deadline (`last_compile_start + time_to_burnout`) is nearest, guaranteeing starvation-free execution under feasible parameters.

## Instructions

### Compilation

The project builds with `cc` using `-Wall -Wextra -Werror -pthread` via the provided `Makefile`:

```bash
make        # Build the codexion executable
make clean  # Remove object and dependency files
make fclean # Remove object files and the codexion binary
make re     # Recompile the project from scratch
```

### Execution

Run the binary with the 8 required arguments:

```bash
./codexion <number_of_coders> <time_to_burnout> <time_to_compile> <time_to_debug> <time_to_refactor> <number_of_compiles_required> <dongle_cooldown> <scheduler>
```

### Arguments

1. `number_of_coders`: Total number of coders and dongles ($\ge 1$).
2. `time_to_burnout`: Maximum time in milliseconds a coder can go without starting a compilation before burning out ($> 0$).
3. `time_to_compile`: Duration in milliseconds of the compiling phase ($> 0$).
4. `time_to_debug`: Duration in milliseconds of the debugging phase ($> 0$).
5. `time_to_refactor`: Duration in milliseconds of the refactoring phase ($> 0$).
6. `number_of_compiles_required`: Target compilations per coder before the simulation completes ($\ge 1$).
7. `dongle_cooldown`: Cooldown period in milliseconds after a dongle is released before it can be acquired again ($\ge 0$).
8. `scheduler`: Dongle arbitration policy (`fifo` or `edf`).

#### Examples
```bash
./codexion 5 610 200 100 100 5 0 edf
./codexion 4 1000 300 200 200 5 50 fifo
```

## Blocking cases handled

### Deadlock Prevention (Coffman Conditions)

A deadlock requires four simultaneous conditions (Coffman conditions): **Mutual Exclusion**, **Hold and Wait**, **No Preemption**, and **Circular Wait**. This implementation breaks two of them structurally:

1. **Hold and Wait (Eliminated via Atomic All-or-Nothing Acquisition):**
   A coder never holds one dongle while waiting for the second. In `acquire_both_dongles`, the thread checks whether both `left_dongle` and `right_dongle` are simultaneously free, past their cooldown, and ready according to the scheduler before setting `is_taken = true` on either resource. If either dongle is unavailable, the coder releases the neighborhood locks and waits on a condition variable without holding any dongle.
2. **Circular Wait (Eliminated via Canonical Lock Ordering):**
   Whenever multiple mutexes must be acquired together in `lock_neighborhood`, the coder locks the relevant dongles in strictly increasing index order (`0` to `N - 1`). Even when acquiring a single dongle in `wait_on_dongle`, the thread unlocks the rest of the neighborhood before sleeping on `pthread_cond_wait` and re-acquires all neighborhood mutexes in ascending index order upon waking, preventing cyclic lock dependencies across the ring.

### Starvation Prevention (`edf` Liveness)

- **Priority Queue per Dongle:** Each dongle maintains a min-heap (`t_heap`) ordered by arrival sequence (`fifo`) or burnout deadline `last_compile_start + time_to_burnout` (`edf`).
- **Paired-Dongle Awareness:** When a coder evaluates whether a free dongle is ready (`is_dongle_ready`), it checks the top of that dongle's queue. Under `edf`, a coder can utilize a free dongle in parallel only if it does not preempt a neighbor with a strictly earlier deadline (`nodes[0].priority < req.priority`), or if that neighbor's paired dongle is currently unavailable (`is_taken` or cooling down).
- **Initial Staggering:** Even-numbered coders apply a bounded initial offset (`1 ms` when `time_to_compile >= 10 ms`) before entering the main loop, breaking initial tie contention at `t = 0 ms` so disjoint pairs start compiling in parallel immediately.

### Cooldown Handling

- Upon releasing a dongle (`release_dongle`), `available_at` is set to `get_time_ms() + cooldown` and `pthread_cond_broadcast` notifies waiting neighbors.
- If a dongle is unheld (`!is_taken`) but `now < available_at`, `wait_on_dongle` computes an absolute `struct timespec` target matching `available_at` and sleeps via `pthread_cond_timedwait`, waking up accurately as soon as the cooldown expires without busy-waiting.

### Burnout Detection & Single-Coder Edge Case

- **Dedicated Monitor Thread:** `monitor_routine` continuously inspects each coder's `last_compile_start` and `compile_count` under `state_mutex`. As soon as `get_time_ms() - last_compile_start >= time_to_burnout`, it sets `is_stopped = true`, logs `<timestamp> <id> burned out` within the 10 ms tolerance window, and broadcasts all dongle condition variables so blocked threads exit cleanly.
- **Single Coder (`N = 1`):** Since two distinct dongles are required to compile, `single_coder_routine` acquires the sole dongle, logs `has taken a dongle`, sleeps until `time_to_burnout` via `precise_usleep`, and releases the resource so the monitor triggers burnout cleanly.

## Thread synchronization mechanisms

Each coder runs in its own POSIX thread (`pthread_create`), coordinated by a dedicated monitor thread (`monitor_routine`). Shared state is protected using fine-grained mutexes and condition variables to prevent data races while preserving concurrency:

- **Per-Dongle Mutex & Condition Variable (`dongle->mutex`, `dongle->cond`):**
  Protects `is_taken`, `available_at`, and the dongle's min-heap `wait_queue`. Threads waiting for a dongle sleep on `pthread_cond_wait` (or `pthread_cond_timedwait` during cooldown) and are awakened via `pthread_cond_broadcast` upon dongle release or simulation stop.
- **Neighborhood Locking (`lock_neighborhood`):**
  Because `is_dongle_ready` inspects the availability (`is_taken` and `available_at`) of a competing neighbor's `paired_dongle` before taking a resource, a coder locks up to four adjacent dongles (its two own dongles plus the two outer dongles of its immediate neighbors) in strictly ascending index order. This guarantees atomic, race-free inspection of neighbor states across the ring.
- **Per-Coder State Mutex (`coder->state_mutex`):**
  Protects `last_compile_start` and `compile_count`. Coder threads update these fields when starting and finishing compilation, while `monitor_routine` reads them concurrently to check burnout deadlines and completion targets.
- **Global Sequence & Control Mutexes (`seq_mutex`, `stop_mutex`, `print_mutex`):**
  - `seq_mutex`: Protects `next_seq` to assign monotonically increasing arrival timestamps for FIFO tie-breaking.
  - `stop_mutex`: Protects the global `is_stopped` flag queried via `is_sim_stopped`.
  - `print_mutex`: Serializes stdout logging in `print_status` and verifies `is_stopped` under the same lock so no status line is ever printed after a burnout or simulation completion.

## Resources

- **POSIX Threads Programming & Synchronization Primitives:**
  - Linux `man` pages (`pthreads(7)`, `pthread_mutex_lock(3)`, `pthread_cond_wait(3)`, `pthread_cond_timedwait(3)`, `gettimeofday(2)`).
  - *Operating Systems: Three Easy Pieces* (Remzi H. Arpaci-Dusseau & Andrea C. Arpaci-Dusseau) — Chapters on Locks, Condition Variables, and Concurrency Bugs (Coffman deadlock conditions).
  - Edsger W. Dijkstra, *Hierarchical Ordering of Sequential Processes* (1971) — Resource hierarchy solution to the Dining Philosophers problem.
- **Debugging & Verification Tools:**
  - Valgrind (`memcheck` and `helgrind`) for memory leak verification and data-race / lock-order validation.
- **AI Usage:**
  - AI assistance was used as a thought partner to analyze concurrency trade-offs, diagnose scheduler edge cases under tight `edf`/`fifo` deadlines, review Helgrind reports, and structure this `README.md` documentation.