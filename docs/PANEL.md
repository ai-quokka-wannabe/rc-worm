# The panel

The User is the brain. A Qt Widgets window on the Program's own thread shows what the worm senses
and takes the User's three words: forward and turn, which the worm's own gait turns into the
angles its servos are asked to hold, and the voice. The tick never waits for it. This page
carries the threads, the seam, the silence rule, the tests and the deployment - and the why of
each. In the organisation's long arc this panel is v0 of the human client, not a throwaway
([VISION.md](VISION.md#rc-worms-part-in-the-arc)).

## The threads, and the order they stop

| Thread | Started by | Owns | Talks through | Stops when |
|---|---|---|---|---|
| **The Grid's tick thread** | the host | `program_tick`, `program_rez`, `program_derez`, the worm | the mailbox: publishes a `SensesSnapshot`, takes an `Intent` | the Grid's business |
| **The Qt thread** | `library_init` (`PanelLib::start`), one `std::thread` | the one `QApplication`, an anchor `QObject`, every window | the mailbox: takes a `SensesSnapshot`, offers an `Intent`; nothing else | `library_shutdown` (`PanelLib::stop`): quit, then join |

Three rules the table enforces:

- **`program_tick` never blocks and never throws.** It copies what the Grid lent into the worm's
  own snapshot, publishes it under a mutex held for the copy, takes the newest intent under the
  same, and returns. It never posts to the Qt thread, never waits for a paint, never allocates.
- **Nothing Qt crosses the seam.** `src/panel/include/panel/panel.hpp` is plain C++20; the
  window reads `WormLib::SensesSnapshot` and `WormLib::BodySnapshot` and writes
  `WormLib::Intent`, all plain structs. Only `src/panel/` includes a Qt header (CLAUDE.md § Rules).
- **A window never outlives its worm.** `program_rez` opens one (blocking until it exists on the
  Qt thread - rez is not the tick), `program_derez` closes it to completion before the worm is
  deleted, `library_shutdown` joins the thread before it returns so the host may unload.

Shutdown, in order: every window closed at its derez; `stop()` posts `closeAllWindows` +
`quit` to the anchor and joins; the `QApplication` dies with the thread's entry function. The
`QApplication` is built **inside** the thread's entry function because Qt requires the event
loop's thread to be the one that built it; `QThread` is the wrong tool here, since the vanilla
side owns the thread.

The lost-wakeup rule, as everywhere in the organisation's C++: state a waiter's predicate reads
(`Runner::up`, `Runner::decided`) is written under the same mutex the waiter holds, and the
notify happens outside it.

A headless Linux is not an error. `PanelLib::start` refuses when no `DISPLAY`, `WAYLAND_DISPLAY`
or `QT_QPA_PLATFORM` is set, because a `QGuiApplication` without a display does not fail - it
aborts the process, which inside the Grid is the one thing this library must never do. The worm
then stands unsteered, which is a worm still.

The same refusal guards the platform plugin. Qt looks for `platforms/qwindows.dll` in its
library paths - the kit's own prefix and the host **executable's** directory, never the DLL's -
so a Qt deployed beside `rc_worm.dll` in `programs/` is invisible to it until the panel says
otherwise: before any `QApplication` exists, `start` asks which directory this very library was
loaded from (`GetModuleHandleEx` from an address of its own; `dladdr` on Linux), adds it with
`QCoreApplication::addLibraryPath`, and then looks for the plugin `QT_QPA_PLATFORM` names or the
desktop's under `platforms/` in every library path. Found: the thread starts. Not found: the
panel refuses, the worm stands - because Qt's own answer to a missing platform plugin is to
abort the host. Both were found the hard way on the first live run: the Grid's process died
with "could not find the Qt platform plugin", and the fix is the pre-check, not a dismissal.

One more thing a harness learns: Windows applies a launcher's "start hidden" flag
(`STARTUPINFO.wShowWindow`) to the **first window the process shows**, and inside the Grid that
is the panel. A host launched normally shows it; a test harness launching the host hidden hides
the panel with it. Not a bug of the panel's, but worth knowing before chasing one.

## The seam

`src/worm/seam.hpp`, vanilla C++20. One `Mailbox` per creature, one slot each way:

- **Senses, tick to panel.** `publishSenses` copies a `SensesSnapshot` (some thirty kilobytes:
  every eye's samples, every ear's band-by-bin energy and its arrivals, every contact, the
  vestibular numbers, the gut and the two amphids' readings) and stamps a generation. `takeSenses(out, seen)` copies only what is newer
  than `seen`. Latest wins: a panel that polls slower than the Grid ticks sees the newest tick,
  never a backlog.
- **Intent, panel to tick.** `offerIntent` is latest-wins for the forward and turn words (the
  `Intent`'s `forward_speed` and `turn_rate`, which the gait reads as fractions of the body's
  bounds). A **call is latched**. The next `program_tick` takes the loudest pending call
  once and clears it. The panel polls every 25 ms and the Grid ticks every 31.25 ms, so
  the latch keeps a later poll from cancelling the call. Only `--program` sends actions
  to Master Control. A watcher can take the same call without sending it.
- **Fixed capacities, counted drops.** The snapshot never allocates. A body richer than
  `SEAM_EYES_MAX` eyes of `SEAM_EYE_SAMPLES_MAX` samples, `SEAM_EARS_MAX` ears of
  `SEAM_EAR_BANDS_MAX` x `SEAM_EAR_BINS_MAX`, or `SEAM_CONTACTS_MAX` contacts is not silently
  trimmed. The seam counts drops from the lists of eyes, ears and contacts, from an eye's
  samples and from an ear's energy and arrivals. A missing list drops every entry it claims.
  A sample with no channels drops too. The geometry inside a station must be present at rez
  as the Program ABI requires. The panel names the losses in magenta. It also counts views
  missing from the declared set without counting a missing array twice. The absent views
  go dark on that tick. Remembered arrivals still carry the tick they came in.
- **The gut.** A pump lasts one tick. On each tick the host delivers, `snapshotSenses` adds
  the reported `intake` to `intake_total`, counts `pumps` and keeps `last_pump_tick` in the
  worm's snapshot. A panel that misses a poll still sees the total on its next poll. The host
  can skip world ticks while the worm is busy. If it delivers ticks 8 and 10, a bite on tick 9
  never reaches the worm and cannot enter the total.

## The silence rule

The panel offers an intent on **every poll**, even when the controls have not changed.
If it falls silent, the worm repeats the last motion without the voice for the next
`PANEL_REPEAT_TICKS` calls to `program_tick`. On the fifth call it brakes. The wave relaxes
until the body comes to rest as the floor lets it.

The four repeats take an eighth of a second with uninterrupted delivery at 32 Hz.
Skipped world ticks spend none of them. If a fresh word arrives on tick 10 and the next
call is on tick 20 with no new word, that call spends one repeat and leaves three.
The wire has its own repeat budget (`LNK_ACTIONS_REPEAT_TICKS`).

`Worm::lastApplied()` names how each tick's answer came to be - `Fresh`, `Repeated`, `Braked` -
for the tests and for a log.

## The window

Drawn from the seam's structs at the Qt side's edge, nothing more than the worm knows:

- **Eyes**: each eye's samples on an equirectangular map of the body frame (forward at the
  centre, up at the top), a disc per sample where it looks, sized by its acceptance angle,
  filled with its value through the panel's exponential curve (one channel grey,
  three as they come). The first body's two eyes of one sample each are two discs.
- **Ears**: the band-by-bin histogram each ear is, bands as rows with their edges in kHz, bins as
  columns. Each arrival marks its onset in cyan if the source is approaching and orange
  if its distance is steady or increasing. Each ear keeps a set of columns for up to 32
  ticks, dimmed after the first tick. New arrivals in that ear replace the whole set.
  The label at the foot of the histogram keeps the tick, count and first arrival's onset and
  radial velocity until the next set replaces them. The worm's own call is the proof: 0.58 ms at both ears (0.2 m at the speed of
  sound) and two echoes off the floor and a riser, seen in the first rehearsal. Since the
  chain scrapes (master-control #34) and the Grid delivers scrapes to creature ears
  (tron-grid-lite #119), a dragging worm hears its own spikes on the floor: both ears light in
  the earliest bins with fading tails - the head's scratch and the seven segments at their
  spacings behind it. The scrape and the steady hum carry energy without an onset to
  range from. Watch for the extra energy as the spikes drag. An arrival column can mark
  a creature's call or the sound of an orb disappearing.
- **Feel.** Each green point marks a contact relative to the head, with X to the right and Z
  down the plan. The circle marks the head. The plan scales to include the furthest contact.
  The normal (`world N xyz`) is a separate reading in world X, Y, Z order. The worm has no
  heading with which to turn it into an arrow on that plan. The rows also give the impulse,
  depth, slip, specific force, angular velocity and irradiance. No speed over the ground: no animal feels one, so since Program
  ABI 12 the worm does not either, and the User reads its motion as the worm does. A text row that shares its height with the plan box stops
  at the box's edge with an ellipsis. Hover over the feel for the full contact rows.
  A `joints` row gives every
  servo's own reading in radians - what each joint holds, not what the gait asked, which is
  the readback the gait has (Etape 8 movement 4: `TglSenses::joint_angles`, reported by the
  world's letter) - and beneath it a `loads` row, the torque each servo holds that angle with
  in newton-metres, a `!` on one holding with its whole declared torque: it has stalled,
  against a wall, a neighbour or the floor's grip (movement 5: `TglSenses::joint_torques`,
  a motor's current sense). Along the bottom runs the chain from above, forward to the right and the
  creature's left up the screen: the segments the body's rez lends the Grid, icosahedra joined
  spike to spike, drawn in the worm's neon because an icosahedron's visible outline is its
  neon, the head brightest with a dot of ink for its eye end. Straight as declared until the
  first tick; from then on bent joint by joint as the servos report, fitted to the strip
  whatever shape the body holds - the one place the panel shows the body it feels rather than
  the body it declared. Where the chain *is* stays the world's, heard through the ears.
- **Smell and gut** (Program ABI 11, beneath the feel): a disc that lights orange for four ticks
  after each pump and is dark between, so the worm's 3.5 Hz pumping reads as a pulse, and beside
  it what this tick swallowed, the pumps reported since rez, the bites they brought and the tick of the
  last (`TglSenses::intake`, counted by the seam). Below, the left amphid and then the right,
  each its eight receptor types as green bars of the bound fraction, empty at the bottom of the
  box and saturated at its top (`TglSenses::odour`). The bars are readings, not a map: nothing
  says which orb, how far or which way, because the worm is not told - a User who wants the food
  swings the head and watches the bars move, as the worm would. A reading outside [0, 1] is the
  world breaking its word, drawn clamped in magenta rather than trimmed silently.
- **Controls with `--program rc_worm`.** The forward, turn (left positive) and voice sliders use
  the body's own bounds. `W`/`S`, `A`/`D` override the sliders while held. `Space` offers a call
  at the voice slider's strength. `X` brakes. Switch windows and the sliders take over again, even if a key
  was down. Close the panel and it offers a brake once, then falls silent until derez. A call
  already latched still reaches the next callback, if there is one. Since the third ruling (2026-08-28: the undulation
  propels) the forward and turn are not a speed and a heading. This body is a chain, a row of
  servos at its pivots with no velocity actuator, and its gait is its own (`src/worm/gait.hpp`):
  the forward word is how hard the wave of joint angles runs - and the other way for reverse -
  the turn word which way the body is bent on top of it, both ramping over half a second the
  way muscles do, and how far the body gets is the floor's answer, read back through the
  senses. The status line says which tick it drew, how many intents it offered, and turns
  magenta when the Grid has been silent for a second.

The stylesheet is scoped to the window by its object name, never set on the application: the
host process owns whatever else Qt draws. The window opens at what its views ask for, bounded
by the screen; the header states the declaration - the chain included - and
`PanelWindow::headerText()` says it for a test.

## The tests

- `seam_tests` (deviceless, the flagship's `testing`): copies whole with drops counted, the
  gut and every amphid's every receptor in its slot; a view with a count and no array counted as
  dropped, never left holding last tick's values; every reported pump counted when only the newest
  tick is taken; the mailbox's latest-once and the latch; the worm's fresh / repeated x4 /
  braked sequence with the test playing the panel; two thousand offers from another thread
  never lose the newest word. One case hands the eight-segment worm ticks 7 and 9 before
  the panel polls. The snapshot for tick 9 must contain both eyes and ears, the arrivals,
  irradiance, touch, all seven joint angles and loads, both balance readings, the bite
  and every receptor on both amphids. Changing borrowed samples after the call must
  leave that snapshot intact.
- `tst_panel` (Qt Test, on Qt Test's own thread): the window draws the newest tick, offers what
  the keys say, latches a call once; the feel draws the declared chain before any tick; the
  smell view draws a saturated receptor in its own amphid's half and nothing in the other's,
  says the seam's pump count, and draws a reading below empty or not a number in magenta; two thousand
  publishes from another thread while it draws, the slowest under a generous bound with the
  measured value in the failure message. Shapes adopted from the owner's `claude-chats-browser`; a `QTRY_` re-evaluates once after it is
  satisfied, so a take that consumes is made to stick.
- **Under ThreadSanitizer, with the panel on** (CI, "TSan with Qt"): the same two suites
  with every access instrumented, on Qt's offscreen platform with the glib dispatcher off,
  so no xcb, X11, D-Bus or glib is in the sanitised process - uninstrumented, built without
  frame pointers, their mutex use confuses the sanitiser's model beyond any suppression's
  reach (the first run said so, in twenty-six reports). Qt itself is not instrumented
  either, so the hand-offs across its blocking queued invokes are made visible by an
  acquire/release atomic on either side in `panel.cpp` - an annotation of what Qt's
  semaphore already guarantees, not a fix - and `tools/tsan.supp` names Qt's own libraries
  and nothing else. The seam is a `std::mutex` the sanitiser sees whole, and a race there is
  the real thing this leg exists to catch. The one tight timing bound is widened under the
  sanitiser, with the measured value still in the message.
- **clang-tidy's concurrency checks, as errors** (CI, on the Linux Clang build with the panel
  on): the `.clang-tidy` the editor runs names every family; CI runs `concurrency-*` alone
  over the sources - the calls that are not thread-safe, `getenv` and `localtime` and their
  kin, which a seam between two threads must never make - with Qt's generated code left out.
- `vtable_tests` (through the DLL, as the Grid loads it): with the panel built, `library_init`
  starts the Qt thread and each rez opens a real window; two hundred ticks of two steered-by-
  nobody worms are zeroes and quick; derez closes, shutdown joins. Under `xvfb-run` in CI.

## Deployment

The Grid looks in `programs/`; the worm and what it needs land there:

- `cmake --install <build> --prefix <where>` installs `rc_worm.dll` / `librc_worm.so` to
  `<where>/programs`. On Windows with the panel built, `windeployqt --compiler-runtime` is run
  on the DLL there, without translations, software OpenGL, the D3D and DXC shader compilers and
  the plugin families a panel of labels and sliders never loads.
- `tools/check_deploy.py <where>/programs` judges the result: starting from `rc_worm.dll` and
  every plugin under it, every import must be beside the worm or Windows' own (the Universal C
  and Visual C++ runtimes count as Windows' own - the redistributable is what
  `--compiler-runtime` ships - as does Windows' ICU, which the MSVC kits link rather than ship).
  The number of libraries depends on the kit. What matters is that the checker reports a
  closed set. CI runs it on every Windows Qt leg.
- The Grid finds them because it loads a Program with its own directory on the search path
  (tron-grid-lite `LoadLibraryEx` with `LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR`; `$ORIGIN` on Linux) -
  proven on the desk with no Qt on the PATH.
- On Linux the library's RPATH is `$ORIGIN`, so a Qt placed beside it is found first and the
  system's otherwise; bundling a Linux Qt is not done here - the Grid on Linux has a Qt 6.11
  kit beside it or on its library path, and `ldd` is recorded per Qt build for the day that changes.

## What survives derez

Each creature gets its own window. The panel keeps no settings between lives.
