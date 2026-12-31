# Architecture

The headers in `include/tileforge/` are the contract between modules. This page explains the rules that the types alone do not show.

```text
                 pop()                 CommandMsg (pipe)
  Scheduler <------------ Supervisor --------------------> Worker 0..3
                          (Engine)   <--------------------
                           |     |     ResultMsg (pipe)        |
                 publish() |     | Event                       | write_temp()
                           v     v                             v
                    tiles/*.tile  dashboard, benchmarks   tmp/*.part
```

| Header | Defines | Owner |
| --- | --- | --- |
| `types.hpp` | `Tile`, `RunConfig`, policies | shared |
| `protocol.hpp` | pipe messages | shared |
| `events.hpp` | `Event`, `EventSink` | shared |
| `scheduler.hpp` | ready queue | Raybaal |
| `terrain.hpp` | tile planning and rendering | Qossain |
| `tile_store.hpp` | tile files, publish, recovery | Qossain |
| `engine.hpp` | supervisor loop | Saad |
| `metrics.hpp` | wait, turnaround and throughput from events | Raybaal |
| `bench.hpp` | repeated runs, medians, speedup, CSV | Raybaal |

## Supervisor

- The engine is one thread. The caller drives it with `step()`, so the dashboard can redraw between steps and headless runs can loop. Nothing in the process may start a thread, because workers are created with `fork()` and no `exec`.
- Each worker slot has two pipes, one per direction. A new child must close every descriptor that belongs to other workers. If it keeps one, the supervisor never sees end-of-file when that other worker dies.
- `SIGPIPE` is ignored in the supervisor, so writing to a dead worker returns `EPIPE`.
- A worker holds at most one tile. Attempts are numbered from 1 for each tile and go up with every dispatch.

## When a worker dies

1. Read whatever is left in its result pipe first. It may have finished its tile just before it died, and that result still counts.
2. Reap it with `waitpid` and emit `WorkerExited`.
3. If its tile is unfinished, push the tile back with the same `arrival_seq` and emit `TileRequeued`. If `max_attempts` is used up, emit `TileFailed` instead.
4. If work remains, start a replacement in the same slot and emit `WorkerSpawned`.

An `Error` result or an `Invalid` publish also follows step 3, without replacing the worker. The supervisor ignores a result whose tile and attempt are not what that slot is running.

## Scheduling

All policies are non-preemptive: the scheduler is asked for a tile only when a worker is idle.

| Policy | Order | Ties |
| --- | --- | --- |
| FCFS | lowest `arrival_seq` | none |
| SJF | lowest `est_cost` | `arrival_seq` |
| Priority | `High` before `Normal` | `arrival_seq` |

Because a retried tile keeps its `arrival_seq`, it does not go to the back of the queue.

## Files

Workers write only to `tmp/`, and only the supervisor writes to `tiles/`. Publishing is a `rename()` within one filesystem, so a tile in `tiles/` is either complete or absent. Recovery still checks the header and checksum of each one. A run directory belongs to one supervisor at a time.

## Events

The engine reports through `Event` and nothing else. The order at start is `RunStarted`, `TileRecovered` for each reused tile, `TileQueued` for each remaining tile, then `WorkerSpawned` and dispatches. The last event is `RunFinished` or `RunStopped`.

Metrics use these definitions:

- **Wait**: total time a tile spends in the queue, including after a retry.
- **Turnaround**: from `TileQueued` to `TilePublished`.
- **Render time**: from `RunStarted` to `RunFinished`.

Recovered tiles are left out of all three averages and of tiles per second.
