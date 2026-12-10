# Test results

Development session: 2026-12-10 to 2026-12-11 (Asia/Riyadh).

| Check | Status | Evidence |
| --- | --- | --- |
| Environment | Verified | Unreal Engine 5.8.4, MSVC 14.44, Windows SDK 10.0.26100 and .NET Framework SDK 4.8. Windows 11 25H2, Intel Core i5-12600KF, 15.86 GiB physical memory and RTX 4060 with 8188 MiB of VRAM. |
| Unreal editor target | Passed | UnrealHeaderTool and C++ compilation built `UnrealEditor-Velocity.dll`. |
| Relay Yard generation | Passed | Unreal saved `Content/Maps/RelayYard.umap` and 11 instanced-mesh-compatible materials. Editor Map Check reported zero errors and warnings. |
| Traversal automation | 4 passed, 0 failed | Acceleration consistency, coasting and braking, steering, and a Play In Editor run passed. See `Saved/Automation/index.json`. |
| Play In Editor | Passed | Injected W, Shift, Ctrl and Space through the player controller. Peak speed was 4200.0 cm/s (151.2 km/h). The runner crossed the first two gates, showed a wider camera field of view, came to a controlled stop, and separately hit the east boundary at X=12186.0 cm with 0.0 cm/s at the end. Jump and reset passed. An automated tier-one lap crossed all eight gates and recorded a 16.57 s session best. |
| Windows package | Passed | AutomationTool built, cooked, staged and archived the Development build. Launched the outer `Builds/Windows/Velocity.exe` and verified Relay Yard, runner, materials, lighting and HUD in the rendered game. Visual record: `Saved/RelayYard-Windows.jpg`. |
| 1080p frame timing | Measured at the start line | D3D12, 1920×1080, RTX 4060. Dropped 150 warm-up samples from the engine's 1,500-frame CSV. Frame time was 3.56 ms median, 4.85 ms at P95, 6.63 ms at P99 and 90.24 ms worst. 1,348 of 1,350 samples met 16.67 ms. A sustained high-speed performance run remains pending. |
| Resource sample | Measured while the package was open | Game working set 1,040 MiB, two-second CPU average 35.6% of 16 logical processors, device-wide video memory 1,746 MiB of 8,188 MiB and GPU utilization 92% at the sample. The archive measured 0.91 GiB. Free drive space fell from 83.6 to 35.3 GiB after setup and packaging. |
