# OpenXR frame pacing

The normal DXVK log (usually FalloutNV_d3d9.log) contains two VR pacing
lines per window of consecutive stereo frames, about 10 seconds at the
target refresh rate. Reproduce the issue during at least 30 seconds of
continuous gameplay. Include the whole log and note where it happened.

- end measures the interval between successful stereo xrEndFrame returns.
- wake measures the interval between xrWaitFrame returns. Both series show
  P50, P95, P99 and maximum in milliseconds. Percentiles use 0.1 ms bins
  and saturate at 200 ms. The maximum retains longer pauses.
- mean_abs_error_ms and error>=1ms compare end intervals with the target
  period. alternating_pairs counts adjacent errors on opposite sides of the
  target, both at least 1 ms away. A stable average can hide alternating
  early and late submissions.
- long>=1.5x counts end intervals at least 1.5 times the budget.
  longest_run counts consecutive long intervals. stalls>=100ms includes
  loading stalls. predicted_gaps counts steps of at least 1.5 periods
  between successive OpenXR predicted display times.
- worst identifies one interval within the window. Its stages are from
  that same interval. after covers work before the next wait, wait_and_events
  includes event polling and the runtime wait, eyes covers host-side
  rendering, sync includes DXVK synchronization, copy includes submission
  preparation, and xrEndFrame includes the handoff. predicted_step is
  independent of these host times.

These are CPU timestamps and runtime predictions. They cannot establish
GPU execution time, actual headset presentation, reprojection, encoder
latency or transport jitter. Compare against the Virtual Desktop overlay
when host intervals are steady but motion still looks uneven.
