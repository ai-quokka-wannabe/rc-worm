# The first life

A worm whose every action a human chose is the creature a world is debugged with. This page is
the recipe for living one, what to look for while you do, and where what you find goes.

## What runs

Three processes, three console windows, all on one machine:

| Process | Command | Its job |
|---|---|---|
| Master Control | `master-control <port> --disk <out>/life.disk --log <out>/life.log` | the world, recorded to a Disk and every intent logged |
| The Grid's window | `TronGridLite 127.0.0.1:<port> --window` | the User's eyes: fly with WASD, look with the mouse, Tab captures the cursor |
| The Grid's host | `TronGridLite 127.0.0.1:<port> --program rc_worm` | rezzes the worm from `programs/` and opens the panel from inside itself |

The script requires the [Windows panel and its complete deployment](DEV_ENV_SETUP.md#the-first-life).
`tools/first_life.ps1` starts all three, waits for Master Control to end (Ctrl+C in its window,
or close it: the world stops on request - the tick in hand finishes, the log gets its end
line, the Disk closes - and the host then leaves on its own), and runs Clu on what was recorded:

```powershell
.\tools\first_life.ps1 -Grid <path>\TronGridLite.exe -MasterControl <path>\master-control.exe
```

The Grid's `programs/` directory must hold the deployed worm - the DLL and the Qt beside it,
judged a closed set (PANEL.md § Deployment):

```powershell
cmake --install build\windows-msvc --config Release --prefix build\windows-msvc-deploy
python tools\check_deploy.py build\windows-msvc-deploy\programs
$programs = '..\tron-grid-lite\build\windows-msvc\src\Release\programs'
New-Item -ItemType Directory -Force -Path $programs | Out-Null
Copy-Item -Recurse -Force build\windows-msvc-deploy\programs\* -Destination $programs
```

Set `$programs` to the directory beside your own `TronGridLite.exe` if you use another build.
No Qt on the PATH is needed: the Grid loads a Program with its own directory on the search
path, and the panel puts that directory on Qt's.

## At the keys

Use `--program rc_worm` to steer, as the script does. With `--watch rc_worm` the panel
can show the worm's senses, but the host sends no actions.

- `W`/`S` run the worm's wave at full strength forward and in reverse, `A`/`D` bend the body
  left and right on top of it - both ramp over half a second the way muscles do, and how far
  the worm gets is the floor's answer - `Space` asks for a call, `X` brakes. The sliders hold a
  course when no key is held.
- Release the keys with the sliders at zero and the next tick asks for rest: the wave relaxes
  and the body comes to rest as the floor lets it. A panel that stalls or dies falls silent, and
  the worm repeats the last motion for four delivered ticks and then brakes the same way - the panel's
  silence rule (PANEL.md § The silence rule).
- The eyes are two discs, head and tail, one sample each: a value above one is the eye looking
  at a neon tube. The ears light the early bins with the Grid's own hum. When the world
  applies a call, the direct sound reaches both ears on that tick. The host can skip that
  tick, or a later snapshot can replace it before the panel polls. Either way the panel
  misses the mark. The direct onset is 0.58 ms while standing, with the ear 0.2 m from
  the voice. Cyan means the distance is falling, orange
  that it is steady or increasing. Each ear keeps the latest set of columns for up to
  32 ticks. A new set replaces them at once. The label at the foot of the histogram keeps
  the last arrival's tick until the next set appears. The feel shows every contact with the
  floor, and what a riser feels like when you drive into one.

## What the rehearsal found

Before the User's life, a scripted one: keys posted to the panel drove the worm seven metres in
a weave with two calls, the window watching, Clu agreeing (1600 ticks, 50 hashes). What it
showed:

- The worm hears its own call as the ABI promises: three arrivals at each ear, the direct path
  at 0.58 ms and two echoes near 12 ms, loudest and first.
- Master Control could not be asked to stop. Closing its window or Ctrl+C killed it, the Disk
  and the log ended where the last tick left them, and Clu said so every time ("the log has
  no end line - the world did not stop on request"). The recording was whole - every tick is
  written as it happens - but a life should end with an end line. Filed as master-control
  issue #31 and fixed there the same day: Ctrl+C (or closing the window) is now a request,
  the tick in hand finishes, the log ends, the Disk closes with its farewell, and Clu has
  nothing to say about the ending. A second Ctrl+C ends the process at once, the old way.
- Nothing yet in the Grid's picture disagreed with the panel's feel. That is what your life is
  for.

## What to look for

The purpose is what the life shows wrong. Watch for, and write down with the tick number from
the panel's status line:

- **The body and the world disagree.** The window shows the worm somewhere the panel's contacts
  do not explain; a riser the eyes saw that the feel never touched; a slip the feel reports on a
  floor that looks flat.
- **Sound out of place.** Listen for a call heard before it was made, an echo from a wall that
  is missing, or a hum louder at one ear while standing still. Before reporting an arrival with
  no visible source, check its labelled tick for an orb disappearing. Its column can linger
  for another 31 ticks.
- **The worm's own scrape.** Dragging, both ears should light in the earliest bins with fading
  tails (its own spikes on the floor, head first, the tail at its spacings behind). When the
  worm stops, listen for the scrape to die away over the Grid's steady hum. The arrival count
  should stay at zero unless a creature calls or an orb sounds as it disappears. A scrape
  has energy without an onset. Record an arrival from a scrape or a scrape that persists
  after the stop against tron-grid-lite or
  master-control.
- **Silence that is not yours.** If the status line says "the Grid has been silent" while
  the world's window keeps moving, note the last tick the panel saw. Check the host and Master
  Control's log before attributing the gap to a late intent. The panel counts polls without
  a new snapshot, so that warning alone cannot tell you whether an intent was refused.
- **The window versus the Disk.** Anything the window drew that a later `--replay` of the Disk
  draws differently.

## Where it goes

Clu's verdict ends the life: `master-control clu life.log life.disk` re-simulates every logged
intent and compares its hashes with the Disk's. Agreed means the Disk is the world it
describes; anything else names the tick that lies.

The script reports the location of a completed life only after Clu succeeds. If Master
Control exits with an error, the script keeps its exit code, tries to close both clients
and skips replay. A client that has already left needs no further attention. If either
client fails to close, the script reports that failure too and skips replay. The script
reports a failure to start Clu separately. Once Clu runs, its exit code decides the result,
even if you capture its diagnostics with `2>&1`. Keep the output directory for diagnosis.

What the life showed wrong goes back as issues to the repository whose business it is - the
Grid (rendering, senses, hosting), Master Control (physics, the roster, the record) or Link (the
wire) - each with the tick, the Disk and the log attached. `docs/BODY.md` and `docs/PANEL.md`
are this repository's own; anything about the worm's body or panel is an issue here.

The Disk and the log of the first life are kept: they are the trigger for the thinking worm
(TODO.md § Later, with triggers), which will be asked to live the same life.
