# Test results

Run these from a fresh Ubuntu checkout after integration. See [requirements.md](requirements.md) for the steps and pass conditions.

| Test | Expected | Actual | Result | Commit |
| --- | --- | --- | --- | --- |
| T01 Scheduling order | FCFS A-B-C, SJF B-C-A, priority C-A-B | | Not run | |
| T02 Worker failure | Tile requeued, replacement started, tile published once | | Not run | |
| T03 Restart and resume | Saved tiles reused, final bytes match a clean run | | Not run | |
| T04 Parallel performance | CSV with 1, 2 and 4 workers, medians and speedup | | Not run | |
| T05 Policy comparison | Average wait, turnaround and high-priority wait per policy | | Not run | |
| T06 Dashboard | Policy, progress, PIDs and failure event match the engine | | Not run | |
