# Build and play VELOCITY

## Play the Windows build

Open `Builds\Windows\Velocity.exe`. Keep the accompanying `Engine` and `VELOCITY` folders alongside the launcher. In this build, close the game with Alt+F4.

## Windows prerequisites

Install Unreal Engine 5.8.4 through Epic Games Launcher. Install Visual Studio 2026 Build Tools with the C++ workload, MSVC x64/x86, Windows 11 SDK 10.0.26100, and the .NET Framework 4.8 SDK and targeting pack. Visual Studio Community with the Game development with C++ workload also supplies the compiler. [Epic installation guide](https://dev.epicgames.com/documentation/unreal-engine/install-unreal-engine) · [Microsoft components](https://learn.microsoft.com/en-us/visualstudio/install/workload-component-id-vs-build-tools?view=vs-2026)

From the project folder in PowerShell, run:

```powershell
.\Scripts\Velocity.ps1 -Action Doctor
.\Scripts\Velocity.ps1 -Action Play
```

The first run builds the editor module, generates the Relay Yard map and materials, and opens the standalone game. Use `-Action Editor` to open the map for Play In Editor, or `-Action Bootstrap` to build and generate without launching the game. Supply `-EngineRoot 'D:\Epic Games\UE_5.8'` if Windows cannot locate the engine automatically.

Run `-Action Test` for Unreal automation and `-Action Package` to build a Development Windows archive in `Builds\Windows`. Automation results appear under `Saved\Automation`. Run `-Action Generate` to refresh the prototype palette's instancing settings and the named map lights.

## Controls

| Action | Keyboard and mouse | Controller |
| --- | --- | --- |
| Move and look | WASD and mouse | Left and right sticks |
| Walk | Hold Left Alt | Hold left stick click |
| Boost | Hold Left Shift | Hold right shoulder |
| Brake | Hold Left Ctrl | Hold left shoulder |
| Jump | Space | Bottom face button |
| Cycle boost tier | X | Left face button |
| Reset the trial | T | Right face button |
| Reduce trail and camera effects | F6 | D-pad down |
| Toggle steering assistance | F7 | D-pad up |

Pass the numbered gates in order. The clock starts at the first gate. The minimap highlights the next gate in orange.
