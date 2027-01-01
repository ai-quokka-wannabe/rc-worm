# Changelog

All notable changes to rc-worm are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- **Claude skills, shared across the org.** `.claude/skills/` gains live-world, windows-build and org-pr-flow - how to run, drive and stop a
  live world, how to build and check on the Windows desk, and the way from a change to a PR - each mirrored verbatim
  in every repo that uses it and improved every time it is used, so no session reinvents them.
- **The README opens with a picture and a way in.** One plain sentence of what rc-worm is, the gait
  figure, and a "Start here" block - the build, test and deploy commands that exist, the good first
  issues and CONTRIBUTING.md - then a Mermaid diagram of the loop, derived from the code: the panel's
  keys and sliders, the mailbox, `Worm::tick`, `Gait::tick`, the Grid and Master Control, and the
  senses back to the panel's views. The building notes below no longer repeat the commands.
- **`docs/figures/gait.svg`, drawn by the real gait.** `tools/gait_figure` ticks `WormLib::Gait`
  itself at 32 Hz through eight scripted seconds - rest, full forward, forward with a full left turn,
  letting go - and writes every joint's servo target as hand-built SVG in the glass-neon look, the
  straight run's crests marked as they step tailward. Same bytes on every rerun (MSVC Debug and
  Release and clang-cl Release agree); built with everything else, run once by `ctest`, never
  installed. `tools/README.md` gives the regenerate command.
- **The gut and the nose felt: Program ABI 11 (chemoreception).** `TglSenses::intake` - what
  the body swallowed this tick, one bite on a pump - and `TglSenses::odour[2][8]` - each
  amphid's bound fraction per receptor type, left then right, never a direction - cross the seam
  into `SensesSnapshot` as link v12's letter brought them to the Grid. A pump lives one tick and
  the panel sees only the newest, so the seam also counts every pump since rez, the bites they
  brought and the tick of the last; nothing is inferred. The panel gains a smell view beneath
  the feel: a disc that lights orange for the few ticks after each pump, so the 3.5 Hz pumping
  reads as a pulse, the count beside it, and each amphid's eight readings as green bars from
  empty to saturated, a reading outside [0, 1] drawn in magenta. No steering: the User is still
  the brain, and the bars are what the User smells with. ABI re-vendored at v11.
- **Every contributor credited, and their copyright kept.** README.md gains a Contributors section that
  lists everyone who helps, for any kind of contribution - code, documentation, bug reports, reviews,
  ideas, answers in Discussions - following the All Contributors specification and its emoji key, kept by
  hand. CONTRIBUTING.md gains Credit and Copyright: how to add yourself to the table, and that contributors
  keep the copyright of what they write - no contributor licence agreement, no assignment, contributions
  licensed under GPL-3.0-or-later like everything else. The copyright notices follow: every source
  file's header and the README's licence line name The AiQuokkaWannabe Authors, not one person.
- **The long arc, in public: `docs/VISION.md`.** The owner's decision (2026-10-10): the
  organisation's full vision is told in every repository's vision doc and on its landing page.
  One persistent Grid where AI creatures live and human Users enter with avatars to meet them,
  every creature and every User on a client of their own, Master Control holding the world and
  keeping every client in sync, a level editor for any Grid shape; creatures whose minds aim as
  high as an animal goes - feeling beings, as biologically realistic in their sentience as can
  be made, animal-level and never human-level - climbing a ladder of senses from the worm
  upwards; and, once the Grid can host a stranger's creature, an invitation to the groups
  simulating AI animals. It is a multi-year arc taken in baby steps, of which the
  server-authoritative half already stands, on one machine. The page carries "The Long Arc"
  word for word, as the other repositories and the landing page do, then this worm's part in
  it: rc-worm, steered from its panel, is v0 of the human client, not a throwaway; the thinking
  worm still comes after, behind its trigger, and does not retire the panel; and the shape of a
  User's own client is named as open rather than guessed. The README links it from its opening
  and from its § The Four Repositories, its doctrine and `TODO.md` say the thinking worm does
  not retire the panel, `docs/PANEL.md` says what the panel is in the arc, and CONTRIBUTING's
  documentation table lists it.
- **The servos' loads felt: Program ABI 10 (Etape 8 movement 5).** `TglSenses::joint_torques`,
  the torque each servo holds its angle with - the world's own current sense through link
  v11's letter - crosses the seam into `SensesSnapshot`, and the panel shows a `loads` row
  beneath the `joints` row, a `!` marking a servo holding with its whole declared torque:
  stalled against a wall, a neighbour or the floor. On the Grid every segment now meets the
  floor, the risers and the air for itself and pitches over an edge; the worm's picture of
  its body on the panel is unchanged, because pitch is not a sense the body reports - the
  vestibular numbers and the touch are how it would know. ABI re-vendored at v10.
- **The joints felt: Program ABI 9 (Etape 8 movement 4).** `TglSenses::joint_angles` - the
  angle each servo actually holds, the encoder's reading the world reports through link v10's
  letter - crosses the seam into `SensesSnapshot`, and the panel shows it twice: a `joints` row
  of the readings in radians beside the proprioceptive speeds, and the chain along the feel's
  bottom now drawn from above and bent joint by joint as the body reports, straight as declared
  until the first tick. The gait stays open-loop for now: what the worm feels is on the panel
  before it is in the controller. ABI re-vendored at v9.
- **The worm brings its own gait: Program ABI 8 (Etape 8 movement 3).** The ABI is re-vendored
  from the flagship: `TglActions` carries `joint_targets[7]`, the angle each servo is asked to
  hold, and `TglCreatureDesc` the Grid's limit for the servos' swing and torque. This body is a
  chain - a row of servos at its pivots, no velocity actuator - and `src/worm/gait.hpp` is its
  gait: lateral undulation, a travelling wave of joint angles four segments long whose crest
  runs tailward so the runners push the body forward, its amplitude the declared swing at full
  forward and nothing at rest, its frequency a fact about this worm (0.45 Hz), the turn a bend
  on top, everything ramping over half a second the way muscles do, reverse running the wave
  the other way. The panel's words are unchanged; what they mean is how hard the wave runs and
  which way the body bends, and how far it gets is the floor's answer. The seam's
  `BodySnapshot` carries the servo bounds. The seam test drives the gait; PANEL.md says so.
- **The panel draws its declared chain.** Along the bottom of the feel view runs the chain the
  body's rez lends the Grid - eight icosahedra joined spike to spike over a floor line, in the
  worm's neon, the head brightest with a dot of ink for its eye end - and the header says it:
  `a chain of 8 segment(s), 0.56 m apart`. The declaration travels beside the Grid's body in the
  seam's `BodySnapshot` (`segment_count`, `segment_spacing`, `segment_radius`), filled from the
  body's own constants - one declaration, two readers. It is decorative on purpose: it never
  moves, because where the chain is and how it waves is the world's, heard through the ears,
  never echoed back to the panel.
- **The guides.** The owner's ask (2026-08-27): every repository of the organisation gets a
  development-environment guide a contributor can follow without struggling. Here:
  `docs/DEV_ENV_SETUP.md` - the short version; every compiler with the Qt 6.11.1 kit it needs and
  where both come from (the Qt Tools, or aqtinstall as CI does it); Windows and Linux step by step,
  panel on or off; what CI runs and how to run every leg at home, the TSan-with-Qt leg included;
  deployment into the Grid's `programs/` and the closed set `check_deploy.py` judges; re-vendoring
  the ABI; the first life; troubleshooting. CONTRIBUTING's kit path typo is fixed and both it and
  the README point at the guide and at the flagship's `RUNNING_THE_GRID.md`.
- **clang-tidy's concurrency checks, as errors, in CI.** The `.clang-tidy` the editor runs
  names every family; the Linux Clang build with the panel on now runs `concurrency-*` alone
  over the sources with warnings as errors - the calls that are not thread-safe, which a seam
  between two threads must never make - with Qt's generated code left out. Its first run found
  one: `displayAvailable` read `DISPLAY`, `WAYLAND_DISPLAY` and `QT_QPA_PLATFORM` with
  `std::getenv` on Linux, which is not thread-safe against a host that touches its environment;
  now `qEnvironmentVariableIsSet`, under Qt's own lock.
- **ThreadSanitizer with the panel on.** A fourth sanitiser leg, "TSan with Qt": the seam
  tests and the panel's Qt tests with every access instrumented, on Qt's offscreen platform
  with the glib dispatcher off - the X stack is uninstrumented and built without frame
  pointers, and its mutex use confuses the sanitiser beyond any suppression's reach. Qt is
  not instrumented either, so the hand-offs across its blocking queued invokes (a window
  built and deleted on the Qt thread at the tick thread's request) are made visible by an
  acquire/release atomic on either side in `panel.cpp`, an annotation of what Qt's semaphore
  already guarantees; `tools/tsan.supp` names Qt's own libraries and nothing else. The seam
  is a `std::mutex` the sanitiser sees whole, and a race there is the real thing the leg
  exists to catch. The panel test's one tight timing bound is widened under the sanitiser,
  the measured value still in the message.
- **The chain: eight icosahedra joined spike to spike.** Etape 7, the owner's ruling
  (2026-08-26). The ABI re-vendored at v7; the body authors the joint - a neon stub, the same
  prism the edges wear, out of the nose spike and out of its antipode, half a joint each, so two
  segments meet tip to tip - and declares the chain when it is lent: `BODY_SEGMENTS` = 8,
  `SEGMENT_SPACING` = a diameter plus two stubs = 0.56 m. Where the trailing segments stand is
  Master Control's (a trail along the head's path) and the Grid draws the mesh once per segment;
  the Program is told nothing of its tail. 204 vertices, 212 triangles. `docs/BODY.md` § The
  chain carries the numbers.
- **The first life, ready for the User.** Etape 5's tooling: `tools/first_life.ps1` starts
  Master Control recording to a Disk and a log, the Grid's window and the Grid hosting the worm
  with its panel, waits for Master Control to end and runs Clu; `docs/FIRST_LIFE.md` is the
  recipe, what to look for and where what is found goes. A scripted rehearsal lived first:
  seven metres in a weave with two calls, the window watching, Clu agreeing over 1600 ticks. It
  found the worm hearing its own call exactly as the ABI promises (0.58 ms at both ears, two
  echoes) and Master Control unable to be asked to stop (filed against it). The ears now keep
  their last arrivals for a second, dimmed, with the tick they came in - an arrival is one
  tick's event, and a human reads slower than the Grid ticks. And the owner's ruling for the
  next etape is written down: the chain, icosahedra joined spike to spike, undulating.
- **The panel: the User is the brain.** Etape 4. A Qt Widgets window on the Program's own thread
  shows what the worm senses - each eye's samples where they look on a map of the body frame,
  each ear as the band-by-bin histogram it is with the arrivals' onsets and radial velocities
  marked, every contact where it happened on the body with the vestibular numbers beside - and
  takes the three controls the ABI carries, from keys or sliders scaled to the body's own bounds.
  The seam between the tick and the window is vanilla C++20 (`src/worm/seam.hpp`): one mailbox
  per creature, plain structs copied whole under a mutex held for the copy, senses latest-wins,
  intent latest-wins with a call latched until a tick hears it, fixed capacities with every drop
  counted and shown by name. The tick never waits for a window; a tick that finds no new intent
  repeats the last for four ticks and then brakes. The Qt thread starts in `library_init`, joins
  in `library_shutdown`, opens a window at rez and closes it to completion at derez; a headless
  Linux is refused rather than aborted. Tested deviceless (`seam_tests`), on Qt Test's thread
  (`tst_panel`) and through the DLL with real windows (`vtable_tests`). Deployed by
  `windeployqt --compiler-runtime` at install and judged by `tools/check_deploy.py`, a closed
  set beside `rc_worm.dll` on every Windows kit; the Grid loads it with no Qt on the PATH
  (tron-grid-lite #117). `docs/PANEL.md` carries the threads, the seam, the silence rule and the
  why. Three catches on the way, all found by running the real thing: `qt_add_executable`
  under clang-cl embeds a side-by-side manifest Windows refuses, so the Qt Test target is a
  plain executable with moc on; Qt looks for its platform plugin beside the host executable,
  never beside the DLL, so the panel adds its own directory to Qt's library paths first; and a
  Qt that cannot find that plugin aborts the host, so the panel checks for it before any
  `QApplication` exists and refuses rather than starts. Then the first steered ticks: with the
  deployed worm hosted in the Grid (no Qt on the PATH), `W` held three seconds moved the body
  three metres along its -Z, one second of `A` turned it to exactly a right angle, and it braked
  when the keys were released - recorded to a Disk that Clu re-simulated and agreed with.
- **`/check-coherence`.** A documentation audit for contradictions between clauses that were
  each right when written, orphaned claims about the tree, facts stated twice against the
  single-source-of-truth table, scope drift and stale "today" sections - and one that is willing
  to conclude the documents are coherent. Adopted from the owner's `setonix-os`; the same file
  in every repository of the organisation.
- **CI with Qt.** Etape 6, pulled forward so the panel is provable the day it lands. Adopted
  from the owner's `claude-chats-browser`: `.github/actions/setup-qt`, a composite action of
  this repository's own (GitHub-owned actions only), runs aqtinstall through `pipx run` pinned
  to a commit, fetches the kit from Qt's own server with every archive checked against Qt's
  SHA-256, caches it restore-only on pull requests and saved on main, and exports `QTDIR`,
  which the workflows pass as `CMAKE_PREFIX_PATH` over the presets' desk paths. `Build with Qt`
  runs the MSVC kit on windows-msvc and windows-clang-cl and the GCC kit on linux-gcc and
  linux-clang - Linux tests under `xvfb-run` with a real font, because the offscreen platform
  ships none and lays text out pathologically slowly - and a third sanitiser leg runs ASan+UBSan
  with the panel on, leaks not counted since the un-instrumented Qt stack reports its own. A
  quick-check refuses a tree where the workflows' `QT_VERSION` and the presets' kit paths
  disagree; Dependabot is pointed at the action's directory, whose pins the workflow scan does
  not see. Each Qt build records the worm's dynamic dependencies, for Etape 4's deployment
  check to judge.
- **The body.** `program_rez` brings a regular icosahedron - twelve vertices on a 0.25 m
  circumsphere, twenty faces wound outward, turned to rest on a face with its nose on -Z where
  the first body's eyes look - with a green neon tube along every one of its thirty edges: a
  triangular prism standing a little proud of the shell, 192 vertices and 200 triangles in all,
  a near-black mirror for the shell and green neon at the Grid's own intensities. Built once
  from the golden ratio in vanilla C++20 (`src/worm/body.{hpp,cpp}`) and lent from the body's
  own storage, exactly as the ABI states. `body_tests` holds it to every rule the Grid and the
  world judge a model by before either sees it, plus face-down, nose-forward and same-bytes-
  twice; `docs/BODY.md` carries the numbers and the why. Proven on every Windows kit and
  panel-off: USABLE in the Grid, grounded on four contacts for two hundred ticks in Master
  Control with Clu agreeing, and seen in the window - a green-edged icosahedron mirrored in the
  floor. Two red-first catches on the way: a mis-listed face (the last face of the standard
  icosahedron table wound inward) and a nose turn the wrong way round, both found by the tests
  before the Grid saw the body.
- **The pins Dependabot cannot see are watched weekly.** Adopted from the owner's `arm-dev-env`:
  `tool-updates.yml` reads each pinned tool version out of the tree, resolves the latest
  release from the tool's own feed, and opens one tracking issue per tool that is behind -
  edited on later runs, closed by itself when the pin catches up. An issue, not a pull
  request: a bump is installed on the desk and its checksum re-recorded, a decision rather
  than a merge button.
- **The markdown linter is pinned and every job has a timeout.** Adopted from the owner's
  `arm-cmake-toolchains` and `claude-chats-browser`: `package.json` + `package-lock.json` pin
  markdownlint-cli2 to the byte, `npm ci` installs exactly that, the cache is keyed on the lock
  file, and Dependabot proposes the bumps - a lint run is reproducible and a new linter release
  can no longer redden an unrelated pull request. Every job carries a `timeout-minutes`, so
  nothing can hang for the six-hour default.
- **Formatting is a gate, under a pinned formatter.** Adopted from the owner's
  `claude-chats-browser`: quick-checks installs `clang-format~=22.1` and runs it `--dry-run
  --Werror` over every tracked C and C++ file, so STYLE.md's claim that the tree is
  clang-format clean is enforced rather than hoped for. The desk runs the same major.
- **Every internal link and anchor is checked per pull request, the external ones weekly.**
  Adopted from the owner's `altium-designer-mcp`: `lychee --offline --include-fragments` in
  quick-checks, installed from its pinned release with a checksum rather than through a
  third-party action, so a dead anchor is a red pull request; and `links.yml`, a scheduled
  workflow that follows the external links too, never blocking a merge on a site elsewhere.
- **The Program that loads.** `rc_worm.dll` / `librc_worm.so`, one exported symbol, a worm
  rezzed, ticked and derezzed behind it exactly as the Program ABI states - vanilla C++20,
  `noexcept` throughout, standing still. The flagship's presets adopted (plus
  `windows-llvm-mingw`), each Windows preset naming its Qt 6.11.1 kit; `libs/testing` and
  `libs/math` adopted; the Program ABI vendored with a drift check in CI. The panel is a stub
  that links `Qt6::Core` and answers `qVersion()` at load, so every kit is proven inside the
  host process; `RC_WORM_PANEL=OFF` builds with no Qt. Proven: all four Windows kits and the
  panel-off build pass their tests, every one of those libraries is USABLE in the MSVC Grid,
  and the MinGW-built worm lived 200 ticks in Master Control's world - rezzed, grounded, left
  with BYE - recorded to a Disk that Clu re-simulated and agreed with. One breakage round on
  the drift check (a vendor copy edited) caught.
- **The furniture, and the worm unpaused.** The organisation's settings mirrored from the
  flagship - editor and lint configuration, `.clang-format` and `.clang-tidy`, the governance
  files, issue and pull request templates, Dependabot for the actions, the cache clean-up
  workflow, and the CI shape with markdown quick-checks feeding the `CI Success` gate; the
  build matrix arrives with the first code. `LICENSE` renamed to `LICENCE`, content untouched.
  The README says what the worm is and the doctrine it lives by; `TODO.md` stages the six
  etapes from the Program that loads to CI with Qt; `.claude/CLAUDE.md` carries the rules.

### Changed

- **The vendored header matches the Grid again.** The comments now describe the chain's
  joints and the angular velocity the world reports, and omit the retired speed reading.
  The declarations and fingerprint stay at Program ABI 12.

- **A first build on either system.** The guides now pass the Linux kit's full path to CMake,
  show how to install the library beside the Grid and explain how to switch the panel back on
  after a build without Qt. The panel picture is dated by its old speed reading. The first
  life now distinguishes the floor scrape from the hum that carries on when the worm stops.

- **The Long Arc has six copies.** The organisation's open research lab,
  [iso-lab](https://github.com/ai-quokka-wannabe/iso-lab), carries the block in its own
  `docs/VISION.md`, so the guard comment above the block in `docs/VISION.md` now says "Change all six
  together". The block's words are unchanged.
- **Qt 6.11.2** (the Tool Updates watcher's #21): `QT_VERSION` in both workflows, the presets'
  kit paths and the guides move from 6.11.1. Built and tested on the desk on every Windows kit -
  MSVC 2022, MinGW 13.1.0, LLVM-MinGW 17.0.6 - and, as a second toolchain against the same
  `llvm-mingw_64` kit, LLVM-MinGW 22.1.7; Debug and Release, 9/9 each. The line the org rides is
  the latest minor: Qt's LTS patch releases past the first are commercial-only, so for an
  open-source Program the current minor is the supported one (6.12 LTS, due in the autumn, will
  be just another latest).
- **clang-format 23** (the Tool Updates watcher's #22): the pin moves from 22.1 in both workflows
  and the guides. Under 23 the formatter reformats nothing in the tree - twenty-seven files
  unchanged - so the gate moves and the code does not.
- `docs/PANEL.md` and `docs/FIRST_LIFE.md` say what a dragging worm now hears: its own spikes on
  the floor, in the ears' earliest bins with fading tails. The scrape itself adds no
  arrivals (master-control #34 sounds the scrapes, tron-grid-lite #119 delivers them to creature
  ears). What to look for, and what would be a finding, is written down for the first life.

### Fixed

- **Keep the tail on the contact plan.** A fixed scale could put a contact on the last
  segment outside the panel. The plan now fits the whole set around the head. The worm
  knows no world heading, so the panel lists normals in world axes separately from the
  body plan and leaves room for the fourth contact above the chain.

- **A first life ends with Clu's verdict.** The launcher used to announce a normal stop
  even after Master Control failed, and a failed replay could still look like success.
  It now checks both exits, skips replay after a failed world and names the directory to keep.
  When PowerShell captures Clu's diagnostics, the script still checks the exit code and
  reports a failure to start Clu separately.
  The first deployment also creates the Grid's `programs/` directory if it is missing.

- **A missing view goes dark on its own tick.** When fewer eyes or ears came in, the panel
  went on showing the previous samples or histogram beside a new tick number. It now clears
  those views and ages any remembered arrival. The seam counts absent arrays and samples
  with no channels as dropped, so an empty copy cannot pass for a reading.

- **A closed panel stops steering.** Closing the window left its timer running until derez, so
  a worm could keep moving on a word the User could no longer change. The panel now offers a
  brake and stops polling. Changing windows releases the keys and leaves the sliders in charge.

- **The worm no longer reads a speed over the ground (Program ABI 12).** The vendored header follows
  tron-grid-lite#190: the Grid filled `body_forward_speed`, `body_vertical_speed` and `body_turn_rate` from the
  world's exact velocity, a sense no animal has (tron-grid-lite#189). The seam and the panel drop them; the panel's
  feel area shows the worm's motion as the worm feels it - the specific force and angular velocity of its inner ear,
  its joints and its contacts.

- **The shared skills learn the day's lessons.** `windows-build` says how to catch a stale CMake cache that turns
  Release into an unoptimised validation build, `org-pr-flow` how parallel PRs, self-filed dismissals and
  `temp_dir()` in tests go wrong, and `live-world` (where present) how to measure a life's timing - mirrored
  verbatim across the repositories.

- **One licence notice, the full one, everywhere.** Every file now carries the FSF's three-paragraph GPL notice
  (the copyright line, the grant, the warranty disclaimer and "You should have received a copy"), the form most files
  already used; the short two-paragraph variant and the one file without a notice are gone. Comments only.

- **Shell scripts keep LF.** `.gitattributes` gains `*.sh text eol=lf`, as link and `.github` now carry: with
  `core.autocrlf` on Windows a script would otherwise check out with CRLF, which bash refuses.

- **The deep audit: what the logs hid, what the seam kept, and what the words said wrong.**
  The panel's Qt Test wrote nothing to ctest's output on Windows: with no console attached Qt
  sends its logging, the test log included, to the debugger, so `-o -,txt` alone left a failure
  silent; `tst_panel` and `vtable_tests` now run with `QT_FORCE_STDERR_LOGGING`, and the comment
  that promised otherwise says why. `windeployqt` shipped the DXC shader compiler
  (`dxcompiler.dll`, `dxil.dll`) that nothing in a panel of labels and sliders loads; the install
  now passes `--no-system-dxc-compiler`. The seam copied a view the Grid sent with a count and no
  array by leaving last tick's samples, energy or arrivals in the worm's one snapshot; such a view
  is now nothing that tick, counted as dropped, as a contact list without its array already was,
  and `seam_tests` holds it. `check_abi_vendor.py` left the header open (a `ResourceWarning`
  under `-X dev`); `check_deploy.py` died with a traceback on a truncated DLL rather than naming
  it, and listed three system DLLs twice. An ear's "beyond the seam's capacity" line was drawn
  over its "last arrival(s)" line; it now sits at the top of the histogram. New tests for what the
  headers promise: the gait never past the declared swing, nothing asked of a joint the body
  lacks, its phase bounded and the same words giving the same angles; a braked worm asking no
  servo to bend; the body's extent at its joint tips. The words: `docs/BODY.md` put both eyes at
  the nose and gave the extent as 0.25 m (the eyes and ears sit in pairs at both ends, and the
  joint tips reach 0.28 m); the issue template's security and discussion links pointed at
  master-control; the pull request template asked for Vulkan validation output and the bug
  report for no Qt kit; DEV_ENV_SETUP's `python -m clang_format` does not run (the package has no
  `__main__`) and its troubleshooting quoted a message `check_deploy.py` never prints;
  `tools/README.md` listed one tool of five; the PR workflow's comment named rustfmt and both
  workflows a distribution Qt nobody installs; comments in `worm.hpp`, `seam.hpp`, `window.hpp`,
  `body.hpp`, `body.cpp` and `gait.hpp` still spoke of a body that stops, three ABI controls, a
  lone segment and one wave per body length; `TODO.md` had no record of Etape 8; `.claude/CLAUDE.md`'s
  CI summary missed lychee and the formatter gate; and this changelog's sections now run in Keep a
  Changelog's order. Unused includes went and missing ones came. The gait figure is byte for byte
  unchanged.
- **The linter's regular expressions are the patched ones.** markdownlint 0.42.0 pins re2js 2.8.6, which has a
  quadratic-time denial of service in lookbehind matching (Dependabot #9 in link, #8 in master-control and the
  siblings' own); `package.json` overrides it to 2.8.7, the patch release. The linter passes as before.
- **The linter's math renderer is the patched one.** markdownlint reaches KaTeX through
  `micromark-extension-math`, whose `^0.16` range cannot reach the prototype-pollution fix in 0.18.2
  (Dependabot #7), so `package.json` overrides it to 0.18.2. The linter loads it and passes as before.
- **The month-end audit: the guide's Qt commands work, and the pin is watched.** DEV_ENV_SETUP
  said its `pipx run aqtinstall` lines were "the way CI does it", but CI pins aqtinstall to the
  commit that supports Qt 6.11's Windows layout, because no release past 3.3.0 carries it; the
  guide now runs that same commit and says why. `setup-qt` claimed `tool-updates.yml` watches
  that pin and nothing did; the watcher gains an aqtinstall row that opens an issue when a
  release newer than 3.3.0 ships. TODO.md said the Linux presets build on the distribution's Qt
  6, which the guide and CONTRIBUTING rightly call too old, and PANEL.md said the same; both say
  Qt 6.11 now, and `find_package(Qt6 6.11 ...)` refuses an older Qt at configure rather than late.
  Etape 3's record gains a note that the body has since become 204 vertices and 212 triangles on
  a spike. The weekly link check gets the flagship's `--timeout 45` and its reason.
- **Every code file carries its notice.** The twelve CMake files, the three `tools/` scripts and
  the CI cache script open with the GPL notice the C++ sources carry, in their own comment syntax.
- **The documents no longer describe the worm before Etape 8.** Read beside `docs/VISION.md`,
  some "today" text still told of an older worm. The README's worm was "standing still for now"
  and "USABLE at ABI version 6" (kept as the history it is, beside today's version 10), its chain
  "the world's to place along the path the head walks", its body resting "on a face", its Qt
  needed on the PATH "until Etape 4 settles deployment", and its window showed "the worm" what
  the worm sees. `docs/BODY.md` called the chain a "kinematic trail, not articulation", and its
  "Not yet" still owed the wave to Master Control and had `program_tick` answering zeroes.
  `docs/PANEL.md` took "the three controls the ABI carries", said the ABI "carries three
  numbers", called the User's word a "forward speed and turn rate", and said that when the worm
  brakes "the body stops". `docs/FIRST_LIFE.md`'s keys drove the worm at "1 m/s" and turned it
  "a right angle a second", and letting go of them braked it by the silence rule, which is for a
  panel that stalls or dies: a live panel offers a fresh word every poll, and with the sliders at
  zero that word is rest. Each now says what this changelog and the code say: a servo at every
  pivot, the worm's own open-loop gait - the keys run its wave and bend the body, and a braked
  worm relaxes the wave and comes to rest as the floor lets it - every segment meeting the floor
  for itself, a spike underfoot, and `windeployqt` beside the library. `TODO.md`'s dated Etape 7
  record stays as written, with a note beside it that Etape 8 superseded its trail and its
  authored wave.
- **CONTRIBUTING's documentation table lists this repository's documents.** It listed the
  flagship's `docs/PERCEPTION.md`, `docs/RELATED_WORK.md` and `docs/TOPOLOGY.md` as if they lived
  here, and none of this repository's own `docs/`. The three now point at the flagship, and
  `docs/BODY.md`, `docs/PANEL.md`, `docs/FIRST_LIFE.md` and `docs/DEV_ENV_SETUP.md` are listed.
- **The cache cleanup runs itself.** `cleanup_caches.yml` was manual-only and had never been
  dispatched here, and its script knew only the Vulkan, markdownlint and CodeQL key families, so
  every `cargo-*`, `npm-*-lock-*` and `qt-*` generation fell into the never-delete fail-safe: a
  changed lock file, toolchain pin or SDK version left the old entry behind until GitHub's own
  eviction. Now, after every green `CI - Main Branch` run, the script prunes `refs/heads/main`
  to the newest entry per family - cargo, npm, npm-markdownlint, Qt (per kit), Vulkan SDK (per
  platform), CodeQL overlay base - and only there, so an open pull request's newer cache can
  never evict main's live one; a closed pull request's caches are reclaimed by a second job;
  the manual dry run stays. The pattern is the owner's arm-dev-env workflow. Verified by a dry
  run on the branch before merging; the same files land in all four repositories.
- **The spikes themselves lie on the axis: the body is pitched 10.8°.** The owner's second
  look (2026-08-28): with the stubs bent to meet on the axis the tips met, but the spikes jogged
  9.4 cm at every joint - nose spike 4.7 cm above the axis, tail spike 4.7 cm below. The body is
  now pitched about X by the waist's elevation, so nose and tail vertices lie exactly on -Z and
  +Z, the stubs run straight along the axis, and two neighbours' spikes meet at one point: spike,
  stub, tip, stub, spike, one line. The body no longer lies flat on a face - it stands on the one
  spike the tilt leaves lowest, a sharp spike on the Grid floor as the ruling has it; the world
  stands it by its lowest point as before. Spacing, eyes and ears unchanged. Master Control's
  chain golden is re-recorded against this body.
- **The joint tips lie on the axis, so two segments meet at one point.** The owner's report
  (2026-08-28): the chain's neighbours were not touching. A waist vertex of an icosahedron
  resting on a face sits 0.1876 circumradii off the horizontal axis, so a stub along the spike's
  own direction ended 4.7 cm above the axis at the nose and 4.7 cm below it at the tail, and two
  neighbours' tips stood 10.5 cm apart on a straight chain. The stub now runs from the spike to a
  joint tip exactly on the axis, `JOINT_TIP_REACH` = 0.28 m out (`(0, 0, ∓0.28)`), kinking by
  the waist's 10.8°; `SEGMENT_SPACING` is twice the reach and unchanged at 0.56 m, the posture
  untouched. Master Control's companion places the chain as rigid rods sharing those tips.
- **The feel's text no longer writes through the plan box.** The owner's report (2026-08-28):
  the contact and vestibular rows ran straight under the body-from-above box. A row that shares
  the box's height now stops at its edge with an ellipsis.
- **The feel is no longer born clipped.** Its size hint (340) sat below its own minimum (420),
  so the layout planned a column the minimum then pushed past the window's edge; and the window
  opened at a fixed 1280 x 720 whatever its views asked for. The hint now exceeds the minimum,
  the minimum is low enough to squeeze onto a narrow screen (the rows elide and the chain scales,
  so nothing is lost when the layout presses), and the window opens at what its views ask for,
  bounded by the screen.
- `docs/FIRST_LIFE.md`, `TODO.md` and `tools/first_life.ps1` no longer say Master Control cannot
  be asked to stop: master-control #31 was fixed the same day it was filed, and Ctrl+C in its
  window (or closing it) now ends a life properly - the log ends, the Disk closes, Clu is
  content. The rehearsal's finding stays in the record as what it was.
- `tools/check_abi_vendor.py check --flagship PATH` reads only a checkout that lives beside this
  repository: the path means what it always meant (relative to where the tool is run), but it
  is normalised, resolved to its real place and refused in words unless it falls under the two
  checkouts' common parent - the four repositories sit side by side by doctrine, so nothing is
  lost. This closes CodeQL's two path-injection alerts on the
  operator's path by code rather than by dismissal, in the same form as `tools/dll_imports.py`.
