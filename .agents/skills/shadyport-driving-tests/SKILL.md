---
name: shadyport-driving-tests
description: Use whenever changing, tuning, reviewing or testing car or motorcycle driving in Shadyport, including handling regressions, fleet physics comparisons, multiplayer lag, network prediction, reconciliation, input replay and driving test reports. Excludes vehicle mesh creation and paint.
---

# Shadyport driving tests

Work from the directory containing Shadyport.uproject. Read the current AGENTS.md, applicable project rules and Docs/Identity/Vehicles.md. Preserve open user sessions. A test request permits testing and reporting. Keep tuning, implementation changes and deferred improvements separate unless requested. Use Development, the shared queue and the project Bulk process when editing or building. Confirm which module is loaded after structural changes.

## Choose the smallest useful test

- For a handling change, establish the unchanged baseline and compare identical cases. Look up Shadyport.TestRoadDynamics in Source/Shadyport/Tests/ShadyportRampTest.cpp. Check prescribed sides and frame rates, peak speed, heading, slip, wheelie and final speed. Compare keyed cases by model, Hz and side. Derive coverage from the current garage. Use TestRamps, TestRollRecovery, TestRampThrottle, Drift or DriftExit when applicable. Run console tests through Tools/RunTest.py with a bounded exit and isolated output. FleetNet checks damage and mesh replication separately.
- For network response use the bundled scripts/road.py. Check the RoadLatency branch of Source/Shadyport/Tests/ShadyportWalkthrough.cpp and the current GarageCars IDs before choosing models. Start with one affected model. For a cross-class smoke test include a car and a motorcycle. Expand to all when requested or when evaluating shared behavior. Include both bikes and the tandem axle truck when relevant.
- For an existing report or logs, analyse those first. Keep each render mode, network profile, build and test variant separate. Compare the same model and conditions on both sides. Archive raw traces, including failures, under output/ next to the project. A rerun gets a fresh directory.

## Run or reanalyse

From the project root in PowerShell, set $road to this skill's scripts/road.py. These examples are independent. Check the port range is free before starting.

```powershell
$road = ".agents/skills/shadyport-driving-tests/scripts/road.py"
python $road --run 7 8 --lag 0 150 --port 19620
python $road --run all --lag 0 150 --port 19720
python $road --run 7 8 9 --lag 150 --stress --port 19820
python $road --run 7 8 --lag 75 150 --render --repeat 3 --port 19920
# Replace the example path with the output directory printed by the runner.
python $road --logs output/driving-example
```

The runner launches sequential host/client pairs through Tools/RunTest.py -n 2 and Tests/Walkthrough.ps1 -Scenario Coast -Pair. It assumes an existing compatible Development build. It records the DLL hash and command for each case. Reanalyse a single folder or named trace files with --logs. The file format is m<ID>_<one-way lag>[_trial].txt. The parser needs both peer verdicts and local prediction telemetry. For historical traces lacking local observations, report their replicated metrics separately. Investigate invalid traces before using aggregates. Do not silently drop cases or retry indefinitely.

## Interpret the evidence

- Lag is injected on both peers. A setting of 150 adds 300 ms round trip. Record measured ping separately if available. Stress adds 35 ms lag variance and 3 percent packet loss per peer. The shared clock comparison assumes both processes run on the same PC.
- Report local prediction, host observation and replicated client response independently. They measure game events. Neither input-to-photon latency nor RPC arrival is measured. Compare acceleration after checking ignition and initial loading. Verify steering exceeds 0.5 degrees after the key press. Count braking only after the brake input. A gear change or bend can otherwise trigger the speed-drop detector.
- Check acknowledgements, unconfirmed input depth, correction before smoothing and the final position gap. Zero replay depth can occur on loopback. Near-zero final error alone cannot establish smoothness. Flag large corrections and inspect stalls and packet delivery. Do not treat maxima from a single run as stable thresholds.
- Use headless runs for throughput. Confirm representative results with a rendered client, ideally with no competing tests. Repeat outliers and keep the original measurement. Report sample counts, median, worst case, incomplete coverage and the difference between simulated and actual Internet conditions.
- A short turn and stop does not validate repeated drift, contact with moving obstacles, airborne control, driver changes or sustained packet loss. Add specific tests only when relevant. Treat the previously observed correction peaks under load as follow-up evidence, not standing authorization to alter physics.
