# balance-car-cpp project instructions

## Project

A C++ rewrite of the Yahboom STM32 self-balancing car. It exists to teach modern C++, keep a clean
embedded architecture, and document the physical bring-up.

Where the project stands — the accepted image,
closed stages with their evidence, open risks, and the next plan — is in **`STATUS.md`**. Read it
before planning or advising on hardware work, and trust it over older plans or sessions.

## Operating rule on hardware

**Disarm and see `DISARMED` before lifting, carrying, repositioning, or touching the wheels.**

Send a disarm byte — a space, or any byte that is not `a` — and read `DISARMED reason=operator`
back before hands go near the wheels. A fault disarms for good; recovery prints `RECOVERED` and does
not drive; only an explicit `a` starts the motors again.

Power off is the fallback and the only stop that does not depend on the serial link. The link is
not a dead-man switch: if the terminal stops responding while armed, cut power rather than
approaching the car. A past-40° tilt stops the car too, but ends with it at an angle in your hands.

The battery cutoff is off. Supervised runs only.

## Working agreement

- The user authors firmware and application source as a deliberate learning workflow. Do not modify
  files under `src/`, `hal/`, `bsp/`, `stm32/`, `simulation/`, `tests/`, or `ros2/` unless the user
  explicitly asks the agent to implement the change. Give focused snippets or diffs one step at a
  time, with the reasoning, and let the user type them.
- The same applies to CAD in SolidCraft (`brass-redesign/`): the user builds every feature,
  sketch and component, and the agent coaches by explaining the concept and the steps (mapped from
  Fusion and SolidWorks, which the user knows). Over the SolidCraft MCP the agent checks the user's
  work with read-only calls (measure, inspect, screenshot, check_parameters). It edits the model only
  when the user asks for that specific change.
- Reviewing, diagnosing, explaining, and planning are welcome. The agent may write requested
  documentation, plans, session notes, learning notes, issue logs, devlog material, and agent
  configuration.
- Never flash firmware without the user's confirmation that the car is disarmed or powered safely.
- Do not commit or push unless asked.
- Commit messages: a subject line, then three to five body lines, as a person would write by hand:
  why, and any behaviour change a reader could miss. Leave out what the diff, plan or session notes
  already say. This overrides any longer default.
- Preserve unrelated working-tree changes. The tree is often intentionally dirty during hardware
  sessions.
- At session start, run `sh tools/switch-check.sh` unless its result is already in context (a
  Claude Code `SessionStart` hook runs it). Report any `TODO` or `STOP` line to the user before
  other work. It checks that MEGA is idle and the repo matches `origin` after an OS switch, and it
  changes nothing.
- For physical-control changes, distinguish measurements from inference, change one control
  category at a time, and specify a safe restrained test.
- A successful build does not verify hardware behaviour. Hardware claims need controlled physical
  tests with telemetry or timing evidence.
- Comments explain non-obvious reasons, hardware constraints, magic numbers, or workarounds. Do not
  restate the code.

### Walkthroughs

The user is learning embedded C++ and ROS 2 from this project. Snippets in chat stay as they are:
focused, one step at a time, with the reasoning. A larger change also gets a walkthrough file that
explains in more depth how it works and the syntax it uses.

- Write one when a change adds a class, function, message or node, touches more than one file, or
  runs past about 20 lines. Skip single-value tweaks (a gain, a constant), one-line fixes and
  cosmetic changes.
- It covers changes the user types and changes the agent makes (`isaac/`, workflow scripts in
  `tools/`, or work the user has explicitly handed over). Write it alongside the chat snippets, so
  the user can read it while typing; after the user types the change, review the diff against it.
- Write it to `walkthroughs/YYYY-MM-DD-<slug>.md` so Mermaid renders in a Markdown preview. The
  chat message gives the snippets as usual, plus the file's link.
- Keep at most 10 walkthroughs. After adding one, delete the oldest by file name until 10 remain:
  `ls walkthroughs/*.md | sort | head -n -10 | xargs -r rm`.
- Layout:
  1. What the change does for the car or the operator, in one or two sentences.
  2. When it spans more than one layer, a small Mermaid diagram: the files grouped by layer, or a
     frame or call as a sequence (for example, a key press through `drive.py`, the serial link,
     `motion_link` and the control loop). Label nodes with file and function names, and quote
     labels that contain punctuation.
  3. Each file, in architecture order (`src/pid` and `src/app`, `hal/interface`, `hal/stm32` or
     `hal/sim`, `bsp`, `ros2/` packages, `tests/`, then records), as:
     - **Summary:** in plain words, what the file does, what the change does, and how it fits with
       the files around it: what calls it, what it calls, and which side of the HAL it sits on.
     - **Code:** the main section of the change as it should end up, usually 5 to 20 lines. Trim
       with `// ...` rather than paraphrase. Skip it for one-line or cosmetic changes.
     - **Syntax:** the main constructs in that code (C++ language and standard library, CMake,
       GoogleTest, rclcpp and colcon, STM32 FWLib registers), one line each on what it does there.
       Explain each construct once per walkthrough; after that, just name it.
     - **Example:** where the file transforms data, a small concrete input (a telemetry line, a
       `$M` frame, a sensor reading, function arguments) and the output it produces.
  4. **How to test it:** the host tests, the firmware build and size check, and for physical-control
     changes the restrained test, what to measure and the pass criteria. Mark which expectations are
     measured and which are inferred.
  5. The reason for any choice that isn't obvious from the code.
- The summary leads; code, syntax and examples support it and don't become a tutorial.
- Durable concepts also go in `learning/` through the `learning` skill.

## Architecture boundaries

```text
src/pid/, src/app/       pure C++ control and application logic
        ->
hal/interface/           hardware-independent interfaces
        ->
hal/stm32/ | hal/sim/    concrete platform adapters
        ->
bsp/                     C++ board-support classes
        ->
stm32/FWLib + CMSIS      retained C vendor libraries
```

- Keep hardware knowledge out of `src/`.
- Keep PID classes usable by both simulation and STM32 targets.
- Treat the legacy C sensor boundary as fallible; do not assume sample freshness or successful I2C.

## Build, test and flash

Two build directories are in use: `build/` for the host tests and simulator, and
`build-fw-stage1-clean/` for the firmware. Those are Windows CMake caches. On Ubuntu the host
tests build in `build-host-linux/`. The firmware builds in `build-fw-linux/` with Arm GNU Toolchain
15.2.Rel1 first on `PATH` (`~/opt/arm-gnu-toolchain-15.2.rel1-x86_64-arm-none-eabi/bin`), the same
GCC 15.2.1 that built every earlier image; keep that compiler when comparing timing.

```bash
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure

docker compose run build

cmake -B build-fw-stage1-clean -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi-gcc.cmake
cmake --build build-fw-stage1-clean
```

On Windows the host build needs a CA bundle, because it fetches googletest via `FetchContent` and
MinGW's GnuTLS has no trust anchors:

```powershell
$env:SSL_CERT_FILE = 'C:\mingw64\bin\curl-ca-bundle.crt'
cmake -B build -DCMAKE_TLS_CAINFO=C:/mingw64/bin/curl-ca-bundle.crt
```

The firmware build returns early under `CMAKE_CROSSCOMPILING` and never reaches `FetchContent`, so
a green firmware build says nothing about the host build's TLS setup.

Flash through the CMake target, which rebuilds if needed, then programs, verifies and resets:

```powershell
cmake --build build-fw-stage1-clean --target flash
```

Without the ST-Link, flash from the Radxa Q6A over the car's USB serial link: copy
`build-fw-stage1-clean/stm32/firmware.bin` with `scp -p`, then run `~/balance-car/flash.sh` on the
Q6A (`stm32flash`, DTR/RTS bootloader entry). The local `tools/flash.sh` copy is damaged; do not
upload it (STATUS.md). Steps, drive tool and safety: `radxa/balance-car-README.md`.
Either way, only flash with the car disarmed or off.

## Project records

| Path | Holds | In git |
|---|---|---|
| `STATUS.md` | current state, accepted image, evidence, open risks | yes |
| `PLAN.md` | broad roadmap | no |
| `ISSUES.md` | running bug and cleanup list | yes |
| `plans/` | prospective implementation handoffs | no |
| `sessions/` | dated session handoffs | no |
| `learning/` | topic-based references with dated additions | no |
| `issues/` | dated retrospective issue records | no |
| `devlog/` | public-facing notes and drafts; read `devlog/README.md` first | no |
| `walkthroughs/` | per-change explanations for larger changes, newest 10 only | no |
| `reviews/` | review findings and adjudications | yes |
| `radxa/` | Q6A setup notes and the drive/flash workflow for the car | no |
| `tools/` | host tools: `drive.py`, `flash.sh`, `switch-check.sh`, `sync-vault.sh`; retired Windows tools in `tools/retired/` | no |
| `Yahboom-Self-Balancing-Car/` | reference source; verify values here, not from memory | no |
| `brass-redesign/` | brass-cage CAD: SolidCraft designs, concept pack, Yahboom STEP copy; start at its `README.md` | no |

The local-only records are synced by MEGA and backed up with FreeFileSync to a second drive and to
Backblaze; they are deliberately kept out of git.

MEGA sometimes creates twin files such as `notes(1).md`. If one appears, merge it into the
unsuffixed file rather than reading or writing the twin.

## Agent workflow skills

One source, two agents. Edit only `.agents/skills/<name>/SKILL.md` (Codex, invoked as `$name`),
then run `sh .agents/sync-claude-skills.sh` to regenerate `.claude/skills/` (Claude Code, invoked
as `/name`). `--check` reports drift. Codex's `implementation-plan` becomes Claude's `plan`.

Skills: `session`, `learning`, `issues`, `implementation-plan` / `plan`, `session-finished`,
`status`, `devlog`, `devlog-review`, `devlog-draft`, `site-update`.

Whenever creating or updating a session document, or finishing a session, reconcile `STATUS.md`
as part of the same workflow using the `status` skill. This is always required, without a separate
request or milestone trigger. In `session-finished`, do it once after the other session records.

`site-update` drafts the profile site's dated updates with the local model and pushes them live to
the site's `main`; its config and ledger are in `devlog/site-update.json`.
