# Requirements

| ID | TileForge must | Checked by |
| --- | --- | --- |
| R1 | Render the same map, byte for byte, from the same seed, grid and tile size, whatever the worker count or policy | T03 |
| R2 | Run one to four worker processes | T04 |
| R3 | Offer FCFS, SJF and priority scheduling, all non-preemptive | T01, T05 |
| R4 | Replace a worker that exits, and retry its unfinished tile | T02 |
| R5 | Resume from the valid tiles already saved in the run directory | T03 |
| R6 | Show tile progress, the policy, worker PIDs and worker events | T06 |
| R7 | Export benchmark results to CSV | T04, T05 |

## Test cases

| Test | What to do | Pass condition |
| --- | --- | --- |
| T01 Scheduling order | One worker. Queue A, B, C together in that order with estimated times 6, 2 and 4. Only C has high priority. | FCFS gives A-B-C, SJF gives B-C-A, priority gives C-A-B. A running tile finishes before the next starts. |
| T02 Worker failure | Kill one busy worker and watch the events. | Other workers keep finishing tiles. A replacement starts, the unfinished tile is requeued, and it is published once. |
| T03 Restart and resume | Stop mid-run, then restart with the same run directory and seed. Compare with a clean run. | Valid completed tiles are reused. The final RGB bytes match the clean render. |
| T04 Parallel performance | Run the same workload with one, two and four workers, clearing saved tiles between runs. | The CSV has render time and tiles per second for each worker count. Median results and speedup against one worker are reported. |
| T05 Policy comparison | Run FCFS, SJF and priority on identical inputs with no injected failures. | Average wait, average turnaround and average wait for high-priority tiles are reported for each policy. |
| T06 Dashboard | Run the app, select a policy, and watch the grid, worker PIDs and a recovery event. | The policy shown matches the run. Progress, PIDs and the failure event agree with the engine output. |

Timed runs are repeated five times per configuration. Results go in [test-results.md](test-results.md).

## Out of scope

Preemptive scheduling, more than four workers, rendering across machines, and a graphical (non-terminal) interface.
