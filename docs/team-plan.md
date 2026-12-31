# Team plan

Each member owns a module and opens the pull requests listed for it. The first pull request is the shared contract, and everything else builds on it.

| Owner | Module | Folders |
| --- | --- | --- |
| Raybaal (lead) | Scheduling and benchmarks | `src/scheduler/`, `src/bench/` |
| Saad | Worker processes and IPC | `src/engine/` |
| Qossain | Terrain and storage | `src/terrain/`, `src/storage/` |
| Hasiam | Dashboard and integration | `src/dashboard/`, `apps/`, `scripts/` |

Tests go in `tests/<module>/`, using the same module name.

## Pull requests

| PR | Owner | Branch | Delivers | Needs |
| --- | --- | --- | --- | --- |
| L1 | Raybaal | `foundation` | CMake, CI, shared headers, these documents | |
| L2 | Raybaal | `scheduler` | FCFS, SJF, priority; T01 | L1 |
| L3 | Raybaal | `bench-metrics` | Metrics from events, benchmark runner, CSV | L1 |
| S1 | Saad | `worker-ipc` | Pipes, message I/O, spawn and reap, worker loop | L1 |
| S2 | Saad | `engine` | Supervisor loop: dispatch, publish, events, stop | S1 |
| S3 | Saad | `crash-recovery` | Replace dead workers, requeue tiles; T02 | S2 |
| Q1 | Qossain | `terrain` | Tile planning and deterministic rendering | L1 |
| Q2 | Qossain | `tile-storage` | Tile file format, validation, atomic publish | L1 |
| Q3 | Qossain | `resume` | Recovery after restart, PPM assembly; storage half of T03 | Q1, Q2 |
| H1 | Hasiam | `dashboard-state` | Dashboard state built from events | L1 |
| H2 | Hasiam | `dashboard-view` | Terminal drawing and keyboard input | H1 |
| H3 | Hasiam | `integration` | `render`, `dashboard` and `bench` commands, demo script; T02, T03, T06 end to end | all of the above |

## Merge order

1. L1, after the whole team has read the headers.
2. L2, L3, S1 to S3, Q1 to Q3, H1 and H2, as their checks pass.
3. H3. Then run T01 to T06 from a fresh Ubuntu checkout and fill in [test-results.md](test-results.md). Raybaal records the T04 and T05 numbers and the CSV.

## Live demo

Show two dispatch orders, kill a worker, restart the app, and compare the final image with a clean render.
