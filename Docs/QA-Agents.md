# QA with agents

In the Shadyport root, use Python with `-B` and Windows PowerShell. These tools complement the [development](Rules/Development.md) rules. Selection by files is an aid. Keep the validations specific to the area and the release suite.

## Before editing

```powershell
python -B Tools/Doctor.py
python -B Tools/Context.py
python -B Tools/Context.py vehicles --json
python -B Tools/QA.py list
```

The diagnosis shows the local Git reference of origin/main, binary dates, Bulk records, queue requests, processes with an MCP port and the most recent QA report. A date does not guarantee that the executable is up to date. The process list does not confirm an MCP connection. The queue records may include abandoned requests. The diagnosis does not remove them. Use --json to consume the result.

The index queries the paths in Git and includes new local files. It accepts an area or part of the name. The suggested rules are a starting point. To add areas or tests, update AREAS in Tools/Context.py and CHECKS in Tools/QA.py.

## Selecting and running

```powershell
python -B Tools/QA.py affected
python -B Tools/QA.py affected Source/Shadyport/Gameplay/Vehicles/ShadyportCar.cpp
python -B Tools/QA.py affected --base HEAD~1 --run
python -B Tools/QA.py run qa guard mcp queues bulk buildqueue
python -B Tools/QA.py run testzone --package
python -B Tools/QA.py run pele amplitudes --capture output/minha-captura
python -B Tools/QA.py run pele --capture output/minha-captura --release reload:0.4:0.7
```

By default, affected only presents the plan. It compares the working tree with HEAD, including staged changes and new and deleted files. In concurrent sessions pass the relative paths of your task. For an unknown file with potential impact, the selection includes rules, TestZone and network and requires manual review. The matches use path names, without analysing C++ dependencies.

With --run, the Unreal scenarios go through Tools/RunTest.py. Walkthrough, Gallery and teams also use the queue when called directly. When there is an outer reservation, it has to cover the maximum number of simultaneous processes of the complete command. For the other Unreal scripts keep the explicit call through Testar.py. --offline skips the Unreal scenarios and keeps the run incomplete if there are any.

Normal mode requires the manifest and the editor module. During a build the manifest may be missing. Use --package only to explicitly test the existing package. The report records the SHA-256 and checks it again at the end. The package result is only valid for that executable.

Pele and amplitudes need a capture of the case under analysis. In pele, a gap above 1.2 cm fails the test. For an intentional release specify the case and the interval in seconds with --release, repeatable. Collisions are still checked in that interval. The test only knows the objects recorded in the capture. Confirm the expected models and the mandatory combinations separately.

## Reading the result

In output/qa each run has its own folder. result.json contains the overall state, the revision, the selection reasons, the invocation and the individual results with command, duration and log. Use invocation in the cwd folder to reproduce and confirm that the files and binaries are unchanged. An interrupted run stays INCOMPLETE.

| State | Overall code | Meaning |
|---|---|---|
| PASS | 0 | All selected tests confirmed success |
| FAIL | 1 | At least one check failed |
| ERROR | 2 | Execution or infrastructure error |
| INCOMPLETE | 3 | Evidence, coverage or review was missing |
| SKIP | 3 | Individual test skipped |

ERROR prevails, then FAIL and finally INCOMPLETE. Walkthrough and Gallery keep the last 1000 records of each log if a failure occurs during the scenario. teams keeps the last 128 KiB per process. The reports stay local. Cleaning up one run does not delete evidence from another.

## Atelier MCP

```powershell
.\Tools\Atelier\Mcp.ps1 Sessions
.\Tools\Atelier\Mcp.ps1 Get -Port 18592 -Name Shadyport.Jump
```

Choose the port listed for the window you want. The switchers require -Port and only write to a Live Development session of the project. For example, to activate the GASP variant in that window, use `./Tools/Atelier/Jump.ps1 GASP -Port 18592`. The client checks the process and the port. The switcher reads the value again after the change.
