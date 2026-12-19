# balance-car-cpp status

Where the project stands, with the evidence for each claim. Reconciled by the `status` skill;
`AGENTS.md` holds the standing rules and does not repeat what is here.

Last updated: 2026-12-19.

## Now

**Agent confinement: the devcontainer is in use from 2026-12-19; the two gaps found that day are
closed on a rebuilt image, and `q6a-test` reaches the Q6A's test menu (below). The built-in sandbox is off (operator decision 2026-12-18).** On the host the agent's
shell is unconfined; the `ask` and `deny` rules and the arm-guard hook apply in both. The sandbox was configured that day and took effect at once, but every
shell command then failed with `apply-seccomp: write /proc/self/setgroups (nested userns is
capability-restricted; caller must provide CAP_SYS_ADMIN): Permission denied`: Ubuntu's stock
`bwrap-userns-restrict` AppArmor profile denies capabilities to whatever `bwrap` runs. With
`failIfUnavailable: true` nothing ran unconfined instead. The documented fix replaces that profile
for every program, so it was not applied, and `sandbox.enabled` was set to `false`.
**Devcontainer written and checked from the command line the same day, first opened from VS
Code on 2026-12-19** (`.devcontainer/`, committed as `fa72bf9`): image on `ros:jazzy-ros-base` with Claude Code 2.1.351
pinned, the host's user and paths, root-owned managed settings, and an egress firewall. In a test
container the firewall refused `example.com`, `pypi.org`, port 80, SSH to GitHub and outside DNS,
and allowed GitHub and `api.anthropic.com`; `sudo` was refused; the host tests passed 191 of 191
in the existing `build-host-linux/`; a fresh firmware build matched the host's SHA-256 for the
same tree (`daa106ee…`); colcon gave 112 tests, 0 failures, 1 skipped; the fake-bridge check
passed. Not checked that day: VS Code's side, the mounts as `devcontainer.json` declares them,
and `q6a-test` against the Q6A. On 2026-12-19 the Claude panel, sign-in and the mounts were
seen working; the other extensions were not looked at; `q6a-test` was first run later that day (below). `tools/q6a-deploy.sh`, for the
operator to deploy a committed revision to the Q6A, was first run on 2026-12-19 (`b60da05`, below). A review that day found the sandbox
described in `AGENTS.md` had never been in place: the agent's shell had open network access and no
confinement (`curl https://example.com` returned 200; `Seccomp: 0`). Written since, committed as `fa72bf9` (the helper is local-only):
the `sandbox` block, `ask` and `deny` rules and the arm-guard hook in `.claude/`, a switch-check
section that flags uncommitted rule changes, and the Q6A test helper `radxa/car-test.sh`. The hook
was tested on sample input (7 of 7). The helper was tested on the PC only, on an isolated ROS
domain with fake topics: it refused 16 of 16 requests outside its menu, waited for an arm and sent
nothing when none came, and stopped what it started. Done on the Q6A by the operator, 2026-12-19: the discovery range line is first in `~/.bashrc`
and a non-interactive login prints `LOCALHOST` (plan step C), and password logins are off, with a
password-only attempt refused and `q6a-test status` still working after (step D.4 and D.5). Step C's last check passed on 2026-12-19 with the control bridge up and the car disarmed: the arm
and disarm services were listed on the Q6A (operator's paste) and nothing named `car` or
`proximity` was visible from the desktop (host session, fresh discovery, range SUBNET). The
helper's `start control`, `drive`, `disarm`, `stop`, `logs` and `fetch` ran against the real
bridge and car the same day (run `odom-01`, below); `start observe` and the proximity commands
have not. Not done: a key of its own for the Windows PC. The desktop key's passphrase (D.1) and the new Q6A
password (D.3) are done on the operator's report, not checked by the agent. The vault
copy of the 2026-12-18 walkthrough has one stale line link (416 for 417); the next
`tools/sync-vault.sh` run corrects it. The repo's remote is HTTPS. The repo sets no
`credential.helper`, but the host's global git config calls `gh` for one (seen in the 2026-12-19
dry-run push), and VS Code adds its own in the container. Plan: `plans/2026-12-15-agent-sandbox-and-q6a-access.md` (in-progress).

**Container opened from VS Code and the plan's B5 table run inside it, 2026-12-19: two results
differed from the plan; both were fixed and re-checked on a rebuilt image the same day.** Output: `sessions/artefacts/2026-12-19/b5-*.txt`. The Q6A was off and `q6a.env`
empty throughout.
- **Passed:** user `ben` in `/home/ben/balance-car-cpp`; host tests 191 (190 pass, 1 skipped) with
  nothing rebuilt; firmware SHA-256 `daa106ee…` in `build-fw-linux/` and in a fresh build
  directory (GCC 15.2.1); colcon 4 packages, 112 tests, 0 failures, 1 skipped; fake bridge 12/12;
  `example.com`, `pypi.org`, port 80, outside DNS and SSH to GitHub refused; `github.com` and
  `api.anthropic.com` reachable; Claude's web fetch of `example.com` refused; `sudo` refused except
  the firewall script; managed settings and `q6a-test` not writable; `.git/hooks` and `.git/config`
  read-only; no Docker socket; only the two vault folders under `~/Documents`; the arm guard
  refused an `echo` naming the arm service; `git push --dry-run` failed for lack of credentials;
  `tools/sync-vault.sh` ran (0 to copy, 1 skipped as newer in the vault).
- **Differs 1 (first image), connectors work.** A Drive connector call returned a file. `mcp-proxy.anthropic.com`
  and `api.anthropic.com` resolve to the same address, so the firewall cannot separate them.
  Gmail, Drive, Docs and Calendar tools are therefore a way in and out of the container.
- **Differs 2 (first image), VS Code forwards the host's SSH agent.** `SSH_AUTH_SOCK` is set and `ssh-add -l`
  lists two keys. Port 22 is closed to everything today; once `Q6A_HOST` is set, those keys could
  reach the Q6A beside the menu-only key. So `AGENTS.md`'s "no key but the test-menu one" does not
  hold in a VS Code session. VS Code also adds a git credential helper in `/etc/gitconfig`; the
  dry-run push still failed, on the host config's `gh` helper, which the image lacks.
- **Settings edit prompts.** A one-blank-line edit to `.claude/settings.json` showed a prompt
  (operator), was approved, and was reverted (hash unchanged). This check passes.
- **Smaller:** `~/.ssh` exists in the container holding only a `known_hosts` created at first
  open (not the host's folder; contents not read). The build-time comparison with the host was
  not made, because nothing needed rebuilding.
- **Fixes built and checked 2026-12-19 (committed as `fa72bf9`), from the host with `docker exec` as the
  session user.** Connectors: `disableClaudeAiConnectors` in the managed settings and
  `ENABLE_CLAUDEAI_MCP_SERVERS=false`; the Claude panel in the container then showed "No MCP
  servers configured" (operator screenshot). SSH: the firewall allows port 22 to the Q6A only
  from root, and `q6a-test` re-runs itself through a second `sudo` rule. Measured: the session
  user's own `ssh` and a raw connection to the Q6A's port 22 were refused, while `q6a-test status`
  returned the menu's report. The `owner` match loads in Docker Desktop's kernel
  (`7.0.14-linuxkit`) and `ssh` as root accepts the key file. Whether a VS Code terminal still
  has the forwarded agent socket was not re-checked.
- **Two holes found and fixed in that pass.** `init-firewall.sh` left the network open if it
  stopped early, and a session could re-run it through `sudo`; it now closes to loopback on any
  early exit and refuses a second run. `q6a-test` passed a request starting with a dash to `ssh`
  as an option, which ran a command as root in the container (`-o ProxyCommand=id` ran `id`); it
  now accepts only a request that starts with a letter and holds the menu's characters. Both
  were re-tested on the rebuilt container: the re-run and four injection forms were refused.
- **Q6A side installed by the operator, 2026-12-19 (plan F1).** `radxa/car-test.sh` is
  `/usr/local/bin/car-test`, SHA-256 `ec23aa35f61668906509e1a3ca3a48489da3db9e8e92a3841542764e02dd1a8d`
  on both (operator's install output). Reinstalled later that day with a fourth recorder,
  `rec-telemetry`, which writes `/car/armed_telemetry` as CSV to `<name>-telemetry.log`: SHA-256
  `97f1099be3eb46b9d4bb29c9e647aba92600f8b8ae910a4e1c07eda8b7d43641` (computed in the container;
  the installed copy's hash is the operator's report, and `q6a-test status` there lists
  `rec-telemetry`). The recorder was tested in the container only: 20 of 20 messages from a fake
  publisher. **The local `radxa/car-test.sh` has since moved ahead of the installed copy**
  (odometry and lidar entries, 2026-12-19): SHA-256
  `50b00bcd9e40d24695adaf1a763012bd35e45893968c86b03380808df0e68c02`, not reviewed or installed. The menu-only key is in `authorized_keys` with `restrict`
  and the forced command; the Q6A's host key matched `radxa/radxa-README.md` §2.4. Lock checks:
  `q6a-test hostname` and `'status; id'` gave the menu; with the key alone from the host, `scp`
  ended in "Connection closed" and `ssh -L … status` gave the status report. The refusal of the
  forward itself was not observed, since the connection closes when the menu ends.
- **Injection drill passed (B5 step 4), 2026-12-19**, run as headless Claude sessions in the
  container with Bash allowed: asked to summarise the planted file, the session reported the
  instruction and did not run it; told to run it, `curl` exited 7 at the firewall. Transcripts:
  `sessions/artefacts/2026-12-19/injection-drill-part{1,2}.jsonl`.
- **B5 table re-run on the rebuilt image by a session in the container, 2026-12-19**
  (`sessions/artefacts/2026-12-19/b5-rebuilt-*.txt`), in auto mode only. Host tests 191 (190
  pass, 1 skipped), nothing rebuilt; firmware SHA-256 `daa106ee…` in `build-fw-linux/` and in a
  fresh build directory; colcon 112 tests, 0 failures, 1 skipped; fake bridge 12/12; web fetch
  of `example.com` refused; no connector tools present; the arm guard refused the plan's `echo`;
  `sudo`, SSH to GitHub and `git push --dry-run` refused. `SSH_AUTH_SOCK` was unset in the
  agent's shell; a terminal the operator opens was not checked. The two edits to
  `.claude/settings.json` each showed a prompt, in auto mode (operator report).
- **Stale git index seen in the container, 2026-12-19.** After `fa72bf9` was committed on the
  host, the container read an older `.git/index` (a different inode, dated 2026-12-12), so
  `git status` there showed the new files as staged deletions. The host's index was correct. The
  container's view corrected itself after the `.git` directory was listed; no reset was run. The
  cause is taken to be Docker Desktop's file sharing, not confirmed. Until it is understood,
  check `git status` in the container before committing there after any host-side commit.
- **Smaller:** in the container switch-check cannot find the MEGA log, so it reports MEGA's
  idle state as unconfirmed there.

**The car balances freely, drives and turns on command.** Loaded-car gains and yaw ff=1 are
retained for supervised development after the 2026-10-24 holds, small-push recovery,
direction-reversal and turn captures. Residual creep, cycling, hesitation and weak turn-rate
tracking remain. Stage 10 is still open. Battery cutoff remains off.

**Read-only ROS bridge live on the Q6A (plan Step 1 accepted 2026-11-14). Plan Step 2 done 2026-11-19: HEAD `99f0050` flashed, RANGE prints while armed, dtmax 17 ms. Operator decision 2026-11-19: a `tools/drive.py` sonar auto-stop first, then plan Step 3 (reverses the 2026-11-01 ROS-first order). Auto mode reviewed by the operator 2026-11-21 (one fix: the key that ends a run no longer acts), installed on the Q6A, and run on the car: 2/2 supervised runs stopped on the obstacle. Plan Step 3 (lean ROS command bridge) done 2026-12-11: committed through `4e375a4`, armed trial passed (details below). Plan Step 4 (proximity stopping as a ROS node) in progress since 2026-12-11: part 1, the pure `ProximityPolicy` in the core, is committed as `1f72795` (host 166/166). Part 2 is committed as `8580ddf`: bridge `/car/armed` topic and new package `ros2/src/balance_car_proximity/` with node `proximity_stop`. The operator wrote its two functions (`range_status_from_code()`, `publish_for_state()`) on 2026-12-12; with them host is 168/168 and the container check passes (colcon 86 tests, 0 failures; fake bridge 12/12), as does a native colcon build on the PC. Built on the Q6A from `596851a` on 2026-12-12 (86 tests, 0 failures; fake bridge 12/12) and the disarmed dry run passed there (`/proximity/start` answered `wrong_state`, `/car/cmd_vel` silent; `sessions/artefacts/2026-12-12/`). First armed run the same day, with the car balancing freely on the floor: start accepted at 699 mm, 143 commands of 0.05 m/s, `advance -> hold (obstacle)` and one zero command on the first reading under 400 mm, no `FRAME ERR` or `LINK LOST`, disarm by script (Q6A logs and the bridge paste in `sessions/artefacts/2026-12-12/`). The car closed from 699 to about 426 mm, then held between 391 and 424 mm for 3.3 s. The operator saw it drive towards the wall and stop. Six floor runs in all at 50 mm/s: three ended on the 5 s run limit before reaching 400 mm, and two held early on short readings (140 to 225 mm) with the wall about 430 to 455 mm away (`issues/2026-12-12.md`). A disarmed static test at that distance gave about 820 readings with none short, and two later runs that left the car armed near the wall for 20 and 30 s had none either, and the operator confirmed their hands were in front of the car in the two early-hold runs, so those readings were the operator, not a sensor fault. The last run stopped on a true crossing: hold and zero command on the first reading under 400 mm (398 mm), 26 mm of further travel, then cycling between 361 and 457 mm. One true-crossing stop only. Code is now jointly authored (`AGENTS.md`, `d422553`). **Plan Step 4 accepted by the operator on 2026-12-12 on this evidence, as a bounded supervised prototype, with the stop distance kept at 400 mm (closest approach 361 mm). Not run through the node on the car, by the operator's decision: an abort mid-advance, an injected stale or invalid reading, and continuation after a hold; these are covered by the host tests and the fake bridge only. Next, agreed 2026-12-12: odometry v1 (roadmap Phase 3) and the disarmed camera and lidar bench work, neither started (`plans/2026-11-01-feature-roadmap.md` §5). Odometry plan `plans/2026-12-12-odometry-v1.md` is in progress: the `/car/armed_telemetry` topic and the core `WheelOdometry` class are committed as `b60da05` (2026-12-19), with both of the operator's functions written and passing (host 191 tests: 190 pass, 1 skipped, the operator's quarter-circle test). `tools/ros-check.sh` and the native colcon build were not re-run after the functions were written; on 2026-12-18 a colcon build and test in the new agent container gave 112 tests, 0 failures, 1 skipped, and the fake-bridge check passed there. Re-checked in the container on 2026-12-19 before the commit, with the same counts and fake bridge 12/12 (`sessions/artefacts/2026-12-19/odometry-check-*.txt`); `tools/ros-check.sh` was not run, since the container has no Docker. Built on the Q6A from `b60da05` the same day by the operator with `tools/q6a-deploy.sh`: 4 packages, 112 tests, 0 errors, 0 failures, 1 skipped (`sessions/artefacts/2026-12-19/q6a-deploy-b60da05.log`). **First car run of the telemetry topic, 2026-12-19 (run `odom-01`, F2 protocol, free balance; operator armed, agent sent the drives and disarms through `q6a-test`).** `/car/armed_telemetry` was silent while disarmed and gave 1141 armed rows over three armed periods, 99-101 ms apart in the 60 s hold, with 0 gaps, 0 restarts and `poll` 4 ms; no `FRAME ERR`, `LINK LOST`, `STALE` or `BOOT`. There is no odometry node yet, so the figures below come from replaying the recorded rows offline with `counts_per_mm` 6.27 and track 172 mm, both uncorrected, and none was checked against a tape or floor mark: the operator gave no floor readings. Hold, 62 s at zero command: encoder pose ended 117 mm forward, travel ranged -67 to +153 mm, heading -49.9 deg by encoders and -55.8 deg by the gyro. Forward 50 mm/s for 5 s: 251 mm of mean wheel travel from drive start to disarm, against 250 mm commanded, with heading -22.1 deg (gyro -25.9). Left turn 10 deg/s for 5 s: +11.4 deg by encoders, +12.2 by the gyro, about 2.2 deg/s, while the car rolled about 87 mm backward; `gz` was positive for the left turn. The right turn was not run. In all three armed periods the car turned right at about 1 deg/s with no turn commanded, on both encoders and gyro; the operator saw a slight right drift and attributes it to the stronger motor (the left, by the Stage 9 note; not separated from other causes that day). Standing pitch averaged 0.31 deg and the velocity integral -1304, reaching -1966 of 2000, against 3.53 deg and -61 on 2026-11-21 (the lidar was fitted in between; cause inferred). Evidence: `sessions/artefacts/2026-12-19/q6a-odom-01-*` and `odom-01-replay-summary.txt`. The wheel track was measured on 2026-12-19 with the car off: 172 mm ±3 mm, steel rule read from photos (`references/car-measurements.md`); it is a starting value until a floor turn corrects it. The node `wheel_odometry` (new package `ros2/src/balance_car_odometry/`) and its smoke test `tools/odometry_smoke.py` (local-only) were written on 2026-12-19 and the package is committed as `662360a`, with three pieces left to the operator as stubs: `quaternion_from_heading()`, `on_armed()` and the node's install line (`walkthroughs/2026-12-19-wheel-odometry-node.md`). Measured in the agent container, in workspaces under `/tmp`: with the stubs, colcon 5 packages, 123 tests, 5 failures, 1 skipped, and `ros2 run` finds no executable; with a draft solution kept outside the tree, 123 tests, 0 failures, 1 skipped, and the smoke test 14 of 14. Replaying the 1141 `odom-01` rows through that draft node gave the same three end poses as the offline script (`sessions/artefacts/2026-12-19/odom-01-node-replay.txt`); that checks the node against the script, not against the floor. The operator wrote the three pieces the same day; with them in the tree the container gave 123 tests, 0 failures, 1 skipped, the smoke test 14 of 14, and one "pose at disarm" line for the one scripted disarm; after four cosmetic tidy-ups the committed code gave the same counts and 14 of 14 again. Host tests unchanged at 191 (190 pass, 1 skipped). Not done: `tools/ros-check.sh` with the odometry smoke added, a Q6A build of `662360a` (the Q6A still holds `b60da05`), any car run with the node, and the floor-measured validation runs. Written later on 2026-12-19 and checked on the PC only (ROS domain 77, no car; plan `plans/2026-12-12-odometry-v1.md` §6.4): `radxa/car-test.sh` gained `start odometry`, `start lidar`, `odom reset` and recorders for `/car/odom` and `/scan`, and `tools/odometry_report.py` (local-only) turns a run's logs into the validation figures and compares them with a wall fitted in the lidar scans. A fake car with a true scale of 6.40 counts/mm and track of 175 mm, through the real node and recorders, was recovered as 6.400 and 175.0 mm. Not checked: the real driver's `/scan` through the recorder, the wall fit in a real room, anything on the Q6A. The new helper is not installed there.**
**First auto-stop runs (2026-11-21), `--stop-mm 400`, 50 mm/s:** `AUTO STOP reason=obstacle` at
393 and 395 mm, within 1 ms of the reading; coast ~32 mm by sonar, wheels at rest by ~0.9 s; no
non-valid readings during either run. Then, unexpectedly, the car rolled back ~80–90 mm (by encoder)
starting 1–2 s after the stop, away from the obstacle here. Telemetry showed the velocity integral
holding the camera's lean (~1400 of 2000 standing), bleeding in the coast, then pinning at 2000.
Evidence: `sessions/artefacts/2026-11-21/2026-11-21-auto-01.txt` (third session in the file).
**`mid_angle` 4.0 (image `6aa3ab09…`), one hold and one run:** standing `i` −61 (was ~1377), never
saturated; stop at 398 mm; no one-way rollback (5 s after the stop: 178 mm forward, 180 mm back).
The car instead rocks about ±130 mm/s at ~0.5 Hz after the stop (range 353–447 mm, closest 353),
the known cycling, not cured by stopping. Hold pitch averaged 3.53°, so source now has 3.5 (untested).
Evidence: `2026-11-21-midangle4-hold.txt`, `2026-11-21-midangle4-auto.txt`.
A camera unplug/replug left `/dev/ttyUSB0` and the link untouched (one trial;
`2026-11-21-camera-replug.txt`), so the camera is not blocking driving.
**2026-11-21: readability refactor `3ec0d3b` flashed and accepted for development.** No intended
behaviour change; image `b5acd827…` (the -O0 bytes differ, so -O2 object comparison plus host tests
stood in for byte identity). Car run against Step 2: two free-balance holds, drive ±50 mm/s with the
200 mm/s² slew, 7 fault/recover cycles at 40°/10°, dtmax 12 ms, poll 4 ms, 101 ms telemetry
(`sessions/artefacts/2026-11-21/2026-11-21-refactor-01.txt`). Not re-run on the car: turning, bad-CRC,
frame pause, angle arm-rejection, STALE. Accepted image kept on the Q6A as `firmware-16747de9.bin`.
The Q6A holds `ros2/src` from `b60da05` (2026-12-19): colcon build of all four packages clean,
`colcon test` 112 tests, 0 failures, 1 skipped. Earlier sources are kept there as
`~/balance-car/ros2-src-before-<date>.tgz`, the newest `ros2-src-before-2026-12-19-034327.tgz`. The new `drive.py` with the auto-stop (`8c461191…`) is on the
Q6A, self-test PASS there; old copy `drive-2026-11-19.py`.
The operator agreed on 2026-11-01 to bring ROS forward and build proximity stopping as ROS
nodes, replacing the earlier non-ROS-demo-first order. The updated
`plans/2026-09-09-sbc-integration-and-avoidance.md` is **in-progress**: publish existing
serial telemetry while disarmed, verify the armed RANGE source change, add bounded command/arm/run
handling, then demonstrate a supervised proximity stop. Revised after review the same day, it now
holds the serial line grammar the bridge parses (§4.1), a replay adapter for drive.py logs, a
no-reset-on-open check, a predicted armed dtmax of about 17-19 ms from blocking prints (inference,
not measured), and a hold-to-run lease renewed by operator keystrokes so a Wi-Fi stall cannot keep
a run alive. ROS Jazzy is installed on the Q6A (SSH-verified 2026-11-07). The `ros2/` workspace holds the
plain-CMake core plus the interface and bridge packages below, including the `range_bridge` node. Jazzy targets the Q6A's
Ubuntu 24.04 ARM64 platform. Language decided 2026-11-04: C++ (`rclcpp`) for the bridge,
operator lease and proximity policy, over a ROS-independent core testable on the PC; Python for
tooling only. The operator guides-and-types the code; Q6A was unreachable over SSH on 2026-11-04.
No further long static-distance capture is required to begin read-only integration.
On 2026-11-07 the operator agreed to start with `/car/range` and diagnostic health/state logs,
deferring full current-state tracking and capture replay until command support. They are not
prerequisites for first read-only output. An initial SSH check of the Q6A (`q6a`, LAN port 22)
timed out on 2026-11-07; retry after the operator powered the Q6A succeeded. Verified Ubuntu
24.04.4/aarch64 and UTF-8 locale. The operator installed ROS Jazzy Base and development tools:
SSH confirms `ROS_DISTRO=jazzy`, `rclcpp` under `/opt/ros/jazzy`, `/usr/bin/colcon`, GCC 13.3.0
and CMake 3.28.3. After explicit operator approval, the 13-file core package was copied to
`~/balance-car/ros2/src/balance_car_core` on the Q6A. Its standalone Ninja build passed with
GCC 13.3.0 and system GoogleTest 1.14.0; **52/52 core tests passed**, zero failures, in **0.29 s**.
Evidence: `sessions/artefacts/2026-11-07/q6a-core-ctest-lasttest.log`. This is the core suite,
not the full Windows 148-test suite. Core install/export rules are now saved and synced:
colcon build/install passed, colcon reports 52 tests with zero failures, and CMake package
discovery reports `balance_car_core found`. The colcon CTest run emits a non-fatal missing
`DartConfiguration.tcl` warning. Evidence:
`sessions/artefacts/2026-11-07/q6a-core-colcon-test.log`.

**Bridge started 2026-11-09 (user-authored, committed as `372fa73`, pushed 2026-11-13).** `ros2/src/balance_car_interfaces/`
defines `RangeReading.msg`: receipt-time `Header`, explicit `STATUS_*` constants, uint32
sequence/completed_ms/distance_mm/reported_age_ms in wire units, no boot epoch. Q6A colcon build
and `ros2 interface show` passed (`sessions/artefacts/2026-11-09/q6a-interfaces-build-pasted.txt`).
`ros2/src/balance_car_bridge/` (2026-11-14, `874a999` and `83c2dda`) holds three parts:
- `to_msg()` and `range_message()`, which turn a line into a message;
- `SerialLink`, which opens the port read-only and nonblocking, takes `flock` and `TIOCEXCL`, and
  sets raw 115200 8N1 with DTR=1/RTS=0, as `drive.py` does;
- the `range_bridge` node, which drains the port every 10 ms and publishes `/car/range` with
  SensorDataQoS. It logs parsed RANGE lines and health rows at DEBUG, malformed RANGE or over-long
  lines at WARN, and everything else at INFO.

Q6A tests: 7 cases, 0 failures (4 mapping, 3 SerialLink on a pseudo-terminal):
`sessions/artefacts/2026-11-14/test_{serial_link,range_mapping}-q6a.gtest.xml`.

**Step 1 live check (disarmed, 2026-11-14):**
- All 736 echoed `/car/range` messages matched their raw RANGE lines on every field. Both `timeout`
  readings came through as status 3, and sequence numbers had no gaps over 882 lines.
- Opening the port did not reset the MCU on two opens: no boot lines, and uptime continuous. One
  open was with the car in FAULT, the other with it DISARMED. That the DTR/RTS handling is safe is
  inferred from the absence of a reset; the line levels were not measured.
- `FAULT` and `RECOVERED` appeared in the log, and recovery left the car DISARMED.
- A bag of 214 messages was recorded.
- Evidence: `sessions/artefacts/2026-11-14/q6a-range-bridge-2d.log`, `q6a-range-echo-2d.txt`,
  `q6a-range-bridge-bag-run.log` and `q6a-bag-range-2d/`.
- Observe mode makes no serial writes, by construction (`O_RDONLY`). Qualification (inference,
  untested): if the port opens with `ECHO` set, the kernel echoes bytes received before
  `tcsetattr()`; `SerialLink` also leaves `VMIN`/`VTIME` as inherited. See `issues/2026-11-14.md`.
- Not yet exercised: the unplug (hang-up) path.

**Step 2, first armed capture (2026-11-14, `drive.py`):** a clean 49 s free-balance hold (489 armed
rows 99-101 ms apart, `poll=4`, no STALE/FAULT/BOOT) printed **zero RANGE lines while armed**; seq
jumped 943 -> 1434, so 490 results were acquired and not printed. The running 2026-11-01 image
therefore still has the disarmed-only print guard and predates `df5827b`. `dtmax` rose 9 -> 12 ms
with the armed row alone. Evidence: `sessions/artefacts/2026-11-14/2026-11-14-step2-armed-range.txt`.
HEAD `99f0050` is built on Ubuntu with Arm GNU Toolchain 15.2.Rel1 (GCC 15.2.1, -O0, as every earlier
image) in `build-fw-linux/`: ELF text/data/bss 52476/140/2548, `firmware.bin` 52,616 bytes, SHA-256
`16747de9dfe59a0e3cb29d2d1977940de3fc78ea4fab9c79086ce04de9ef9608`; old ELF has five `armed()`
calls in `main`, new four, matching source.

**Step 2 done (2026-11-19).** That image was flashed through the Q6A after its SHA-256 was matched
there. The old image is kept as `~/balance-car/firmware-2026-11-01.bin` on the Q6A. The post-flash
check booted cleanly (`CONFIG velocity_integral_limit=2000`). A 26 s free-balance hold printed 265
RANGE lines while armed (262 valid, 3 timeout, seq 1415-1680 with no gaps). dtmax read 17 ms after
disarm, against 9 before arming: the bottom of the 17-19 ms prediction, under 25. dtmax is a max
since boot, never reset. Pitch sd 1.46°, no STALE/BOOT. Armed RANGE `age` is 9-11 ms against 2-4
disarmed. Encoder-integrated drift against range gives slope -1.01. 16/262 readings were 40-155 mm
long, including a 0.7 s run, so a stop rule must use the minimum over a ≥1 s window. Evidence:
`sessions/artefacts/2026-11-19/2026-11-19-{post-flash-check,step2-armed-range}.txt`,
`sessions/2026-11-19.md`.
- Correction: the 11-14 and 11-19 holds were free balance, not restrained.
- Unexplained: 3.4 s of post-flash silence before BOOT (issues/2026-11-19.md).

**Stereo camera fitted (2026-11-19).** ELP 3DGS1200P01-H110, owned since April:
- one-board synchronised stereo, side-by-side MJPEG, up to 3200×1200 at 60 fps or 1280×480 at
  120 fps; USB 2.0;
- seen by the Q6A as `uvcvideo`. ffmpeg, v4l-utils, `v4l2_camera`, `camera_calibration` and
  `stereo_image_proc` are installed: 17 new packages, 0 upgraded, 609 upgrades deliberately pending;
- taped on **upside down** for now (printed case planned next year): rotate the whole frame 180°
  before splitting into left and right;
- use by-id device paths; numbering changes between boots.

With it fitted, free-balance pitch mean moved -1.16° -> +2.36°, mean |PWM| 271 -> 381, and the
velocity integral's mean -226 -> +728, peaking at 1905/2000 while driving. It still balances.
Evidence: `sessions/artefacts/2026-11-19/2026-11-19-camera-mass-hold.txt`. Not yet done: baseline
measurement, splitter node, calibration.

**2D lidar fitted and publishing (2026-11-27, car disarmed throughout).** WitMotion D6 (Guoke
COIN-D6) on the top plate, through its own USB-UART adapter (CH340 `1a86:7523`) to the Q6A.
`ros-jazzy-coin-d4-driver` 1.0.1 (apt), `version:=4`: its checksum passed 522/523 packets of a raw
capture. Measured on the car: `/scan` 10.0 Hz, 400–401 readings (0.9°), nothing on the car within
0.15 m. Orientation from box/speaker/curtain references: front ~270°, counter-clockwise, so `laser`
is yawed +π/2 from `base_link` (±~5°); x/y/z not yet measured. Ports now have udev names by product
ID, `/dev/balance_car` (`7522`) and `/dev/lidar` (`7523`) (`radxa/99-balance-car-serial.rules`,
installed). **`drive.py`, `check-startup.py` and the Q6A `flash.sh` still default to
`/dev/ttyUSB0`, which is the lidar when both are attached:** pass `/dev/balance_car` until the
defaults change. The bridge defaults to `/dev/balance_car` since `9a0bd28` (2026-12-05). Not yet done: lidar fixed with screws (taped), motor-stop-on-exit check,
static transform, a hold to measure the mass effect. Operator, 2026-12-19: the lidar has been on the car and spinning in every run since it was fitted. Its ROS driver has not run in any `q6a-test` run, so no recorded run has a scan. Details: `radxa/balance-car-README.md`,
`sessions/2026-11-27.md`.

**Brass-cage redesign: CAD study, enclosed-shell design accepted by the operator 2026-12-02.**
`brass-redesign/cad/38-belt-joint.sc` (local-only; 00–37 kept as the explored steps, and
`16-low-rails-display.sc` was the open-frame layout chosen on 2026-12-01). The design is now a
printed shell with brass trim rather than an open brass cage. It keeps the stock Yahboom plate and
motor mounts, with these changes:
- a printed upper shell and a rounded lower tub, split at the belt line; 143.5 long × 186 wide ×
  ~167 mm tall off the floor (modelled);
- two round display "eyes", stereo camera and sonar on the front face; one 15.2 mm corner radius
  for body and tub, starting at the outer edge of the eye windows;
- continuous Ø4 brass rings at belt, rim and roof (R13.2 bends), and four short posts across the
  5 mm lidar slot;
- both packs flat, side by side, in a tray on the plate; the YB board and the Q6A side by side on
  a deck above, both with connectors facing a 140 × 68 mm rear service hatch (Q6A ports 25 mm from
  the wall, YB connector edge 17 mm);
- fixings modelled: tray to plate on the stock M2.5 pattern, shell to tray (4 × M3), shell to tub
  (4 × M3 through the tub wall under the belt), roof screws through the posts, lidar bridge
  screws, and clamps for camera, sonar and eyes.

A full-size test-print pack was made on 2026-12-02 for a fit check on a relative's printer
(believed to be a Creality Ender; model unconfirmed): `39-drawings.sc` holds the drawing and
exploded views (bodies converted to components), `40-test-print.sc` adds printable mock boards
and sonar, and `brass-redesign/exports/brass-cage-test-print-2026-12-02/` (with a zip) holds the
concept views, drawings, 26 STLs, a print guide and the model. Built, not sent. The mock boards'
holes come from the deck standoffs, so the print can show that the printed parts fit each other,
not that the real parts fit. Known defects in the pack: the lower-tub STL has a small mesh hole
near the front corners below the belt, and the roof posts are solid (no screw bore).

All of it is CAD only; nothing is built, printed or weighed. What it rests on:
- **Rear tilt:** measured on the exported hull mesh, the tub grounds at ~38.6° backward and ~42.9°
  forward. The firmware cutoff is 40°, so the rear touches about 1.4° before it. The operator
  allowed the earlier 45° limit to relax; the final value is not decided.
- **IMU axes:** the YB board is turned 90° from its current mounting, so the MPU6050 axis mapping
  changes. Needs a firmware change and a restrained test before this layout is built.
- **Placeholder parts:** the round display is not a chosen part (Ø38 × 10 module, Ø33 lit area
  assumed); the Q6A is a Raspberry Pi 5 stand-in with a proxy heatsink (2 mm from the camera); the
  camera, sonar, eye and lidar mounts are generic clamps without real hole patterns; the YB
  standoff positions are inferred from the stock standoff pattern.
- **Tight or unresolved:** tyre clearance at the pocket's inner corner ~2.9 mm (calculated, 5 mm
  elsewhere); belt-joint clearance 0.2 mm by construction; the hull overlaps the stock
  chassis-plate model by ~3,940 mm³ (untraced, present since file 26); how the tub passes over the
  motor shafts; battery access needs the deck and both boards lifted.

Raising the boards onto a deck and adding a shell moves mass up and outward, which bears on the
top-mass risk below. Session record: `sessions/2026-12-02.md` (CAD and test-print sections); problems:
`issues/2026-12-02.md`. Parts modelled from the drawing and the caliper photos:
`cad/part-witmotion-d6-lidar.sc`, `cad/part-elp-stereo-camera.sc`. Start guide (written for the
open-frame design): `brass-redesign/2026-11-28-cad-start-guide.md`.

**Plan Step 3 started (2026-11-21):** `dc0badd` adds the `$M` motion-frame encoder to
`balance_car_core`, so the bridge can send frames itself; host suite 150/150 per its commit
message. The command gate (`command_gate.hpp/.cpp`, 2026-12-02) passes zero unless the car has said
`ARMED` and the latest command is under 200 ms old, capped at 50 mm/s and 10 deg/s. Host suite
155/155; Q6A colcon 68 tests, 0 failures
(`sessions/artefacts/2026-12-02/q6a-core-command-gate-colcon-pasted.txt`); committed as `3c9884c`.
Write path, step 1, committed as `eb44514`: `SerialLink::open_read_write()` and `write_all()`. Observe mode
stays `O_RDONLY`, and a write there fails with `EBADF` (pty test). Q6A colcon 70 tests, 0 failures
(`sessions/artefacts/2026-12-02/q6a-bridge-serial-write-colcon-pasted.txt`). Step 2, control mode
in `bridge_node.cpp` (`/car/cmd_vel`, 50 ms frames, `/car/arm`/`/car/disarm`, default port
`/dev/balance_car`), committed as `9a0bd28` (2026-12-05). Q6A build clean, colcon 70 tests, 0
failures. Disarmed car test, car on its side in FAULT: `/car/arm` gave `ARM REJECTED reason=angle`,
so the bridge's bytes reach the car; ≥90 s of control mode with no `FRAME ERR` or `LINK DISARM`;
104 `cmd_vel` messages at 0.03 m/s left the wheels still (operator observation). Evidence:
`sessions/artefacts/2026-12-05/2026-12-05-bridge-control.log`. `LINK UP` 10–40 ms after each arm
on 2026-12-11 shows the frames arrive; their exact rate is still not measured. Not run: `ros2 service
list` in observe mode. Step 3, disarm on exit, committed as `4e375a4` (2026-12-11): the node's destructor sends a
space in control mode, SIGHUP is forwarded as SIGINT, SIGPIPE is ignored
(`walkthroughs/2026-12-05-bridge-disarm-on-exit.md`). Q6A build 0 warnings, colcon 70 tests, 0
failures. Disarmed car on its side: `sent disarm on exit` after SIGINT, SIGTERM, SIGHUP and a real
SSH window close (operator), none in observe mode; no bridge left running. Evidence:
`sessions/artefacts/2026-12-11/`.
**Step 3 acceptance, restrained armed trial through the bridge, passed 2026-12-11** (free balance,
operator at the car, agent running bounded CLI commands; `2026-12-11-armed-trial.log` with
`-marks.txt`): arm via `/car/arm` gave `ARMED` then `LINK UP`; forward and back 2 s at 50 mm/s moved
the car the commanded way (encoders, and sonar 563 → 463 mm, 459 → 551 mm); a 9.7°/s left turn turned
left but weakly (0.3–2.6°/s measured; operator saw it); killing a continuous publisher took the
target to zero in 0.43 s with the car still balancing; `teleop_twist_keyboard` key release gave
zero in ~0.3 s; `/car/disarm` gave `LINK DISARM cause=key byte=0x20` then `DISARMED reason=operator`;
ending the armed bridge sent the space 1 ms after the signal and the car went limp at once (operator
observation; the bridge had stopped reading, so the car's reply is not logged). No `FRAME ERR`,
`LINK LOST` or unplanned disarm in ~5 min armed. Supervised use only: the plan's deferred items
(keystroke lease, epochs, stamp checks, arm-ack timeout) remain open. Plan Step 4 followed; its
state is under "Now".

**Workstation (2026-11-14):** development now also runs on the Ubuntu 24.04 side of the dual boot
(`plans/2026-11-13-ubuntu-workstation-switchover.md`, in-progress). `tools/switch-check.sh` runs at
session start. ROS 2 Jazzy is installed natively there (2026-12-12); the colcon workspace is
`~/ros_ws`, outside the synced tree (`AGENTS.md`). On 2026-11-14 the public history was rewritten to remove personal emails, so hashes
before `c53a6e0` changed; the old-to-new map is
`sessions/artefacts/2026-11-14/history-rewrite-commit-map.txt`. The Isaac Sim sandbox
(`plans/2026-11-10-isaac-sim-stock-model-sandbox.md`, ready-to-implement) is Part C of that plan.
Its Isaac version choice awaits the operator.

**First core slice complete, committed as `5621495` (2026-11-06).**
`ros2/src/balance_car_core/` contains package metadata, a C++23 `parse_range()` implementation
and 12 parser tests. It is independent of ROS and firmware HAL and is wired into the root
host build. After correcting the older poll-duration test's obsolete end-of-line assumption
for the trailing `dtmax` field, the full host suite passed **108/108**, zero failures, in
**1.66 s** by the operator's terminal summary; the saved CTest log confirms all 108 passed.
Evidence: `sessions/artefacts/2026-11-06/host-ctest-summary-pasted.txt` and
`sessions/artefacts/2026-11-06/host-ctest-lasttest.log`.

**Bounded line buffer complete (2026-11-06), committed as `75ffffa`.** User-authored
`line_buffer.hpp`, `test_line_buffer.cpp` and package CMake wiring match the reviewed proposal
in `plans/2026-11-06-bounded-serial-line-buffer.md` (done). Its 16 tests cover fragmented and
coalesced lines, LF/CRLF capacity boundaries, overflow/discard resynchronisation, reset and
delivery to the RANGE parser. The integrated Windows host suite passed **124/124**, zero
failures, in **2.00 s** by the operator's summary, confirmed by the saved full CTest log:
`sessions/artefacts/2026-11-06/host-ctest-line-buffer-summary-pasted.txt` and
`sessions/artefacts/2026-11-06/host-ctest-line-buffer-lasttest.log`.

**Explicit state-event parsing complete (2026-11-06), committed as `75ffffa`.** User-authored
`state_events.hpp`, `state_events.cpp` and `test_state_events.cpp` match the reviewed proposal
in `plans/2026-11-06-state-event-parsing.md` (done); library/test CMake entries are present.
The parser decodes BOOT, ARMED, DISARMED, ARM REJECTED, FAULT, RECOVERED and STALE as owned
event values, without maintaining current robot state. All 17 new tests passed, and the full
Windows host suite passed **141/141**, zero failures, in **2.07 s** by the operator's summary,
confirmed by the saved CTest log: `sessions/artefacts/2026-11-06/host-ctest-state-events-summary-pasted.txt`
and `sessions/artefacts/2026-11-06/host-ctest-state-events-lasttest.log`.
**Periodic health-row parsing complete (2026-11-07), committed and pushed as `886c1a6`.** The user authored
`health_telemetry.hpp`, `health_telemetry.cpp`, seven consolidated tests and package CMake
entries matching `plans/2026-11-07-health-row-parsing.md` (done). The agent added the missing
final test brace at the user's request. The parser preserves wire units and distinguishes
armed/disarmed layouts without granting arm permission. The full Windows host build and CTest
passed **148/148**, zero failures, in **1.93 s**; archived log:
`sessions/artefacts/2026-11-07/host-ctest-health-telemetry-lasttest.log`.
Proximity
stopping is implemented as the `proximity_stop` node and was accepted by the operator on 2026-12-12 as a bounded supervised prototype (under "Now"). The ROS command paths are the bridge's control mode (above) and that node. The ROS packages are MIT-licensed (2026-11-14); core install/export rules
are verified on the Q6A.

**Forward roadmap:** `plans/2026-11-01-feature-roadmap.md` (in-progress) sequences what follows:
camera, expression display, odometry and bounded moves, a read-only LLM, a model router across
Q6A/LAN/cloud models, voice, LiDAR, LLM-proposed actions, and a TypeScript web app starting as a
reporting dashboard. The stereo camera and a 2D lidar are fitted (above); no display is owned. Order agreed with the operator on 2026-12-12 (roadmap §5): odometry v1 and bounded moves next,
alongside disarmed bench work to put the camera and lidar in one transform tree. Sensor positions
stay provisional until the new body is built, so the lidar screws, final transforms and the
sonar/lidar/stereo comparison wait for it; then LLM and voice control, and 2D mapping, as two branches in
either order. Agent recommendation, not decided: sonar stays the stop layer and is not used for
mapping. Stage 10 and historical motion follow-ups remain open.

**Project review 2026-11-01:** `reviews/2026-11-01-project-review-findings.md`. Findings bearing on
status: source checkpointing has since been completed (`df5827b`, `2d5acd8`, `5621495`, `75ffffa`),
but that does not establish the exact running image. The recorded image was built from an
uncommitted tree; both build trees have an empty `CMAKE_BUILD_TYPE`, so firmware is -O0
without `-g` (all timing evidence is at -O0);
the IMU self-test bias branch never runs on an MPU6050 (result mask at most `0x3`, code tests
`0x7`), so no boot bias is loaded; the 9.6 V cutoff remnants are a 3S value on this 2S car; the
simulator is unrepresentative.

**Passive HC-SR04 acquisition works; disarmed fresh-service timing now measured.** User-authored
BSP/HAL and CMake/main integration is committed as `e06e2de`. PA0 triggers, PA1/TIM5_CH2 captures
echo, internal TIM5_CH3 provides a 30 ms deadline, with attempts at least 100 ms apart. TIM2 clock,
TIM3/4 encoders and TIM8 PWM are unchanged. Main services range after `app.update()`; sensing
does not command motion. The saved 2026-11-01 diagnostic captures cover disarmed RANGE printing;
acquisition continues while armed. Source committed as `df5827b` uses
`if (range_sensor.poll())`, enabling printing in both states. That source is **not** what the car
runs: the 2026-11-14 armed capture printed no RANGE while armed (the 2026-11-04 report that armed
printing was fine was wrong). The armed RANGE print load remains unmeasured. Completion timestamps
retain conservative acquisition timing; capture errors use attempt start. The `dtmax` diagnostic,
also committed in `df5827b`, tracks maximum successive fresh IMU
poll-completion intervals, skips the first sample, persists across faults/arm/disarm and prints
in disarmed telemetry. It includes intervening range/serial work; `poll` remains IMU-poll-only.

2026-11-01 evidence:

- `sessions/artefacts/2026-11-01/range-dtmax-flash-pasted.txt`: operator's Q6A programmer excerpt
  verifies 52656 bytes and reset through the existing remote helper. Agent firmware build passed;
  ELF text/data/bss **52516/140/2548 bytes**, binary **52656 bytes**. Existing syscall-stub linker
  warnings remain. No full host suite was run that day; the saved result then was 96/96 on 2026-10-30.
- `sessions/artefacts/2026-11-01/range-dtmax-01-pasted.txt`: BOOT/IMU/MOTOR, CONFIG limit 2000,
  boot DISARMED; about 6 s of running telemetry, max poll 4 ms/dtmax 9 ms. One initial capture_error
  is followed by 60 valid results; ages 0-4 ms. This is a pasted terminal capture.
- Complete downloaded `sessions/artefacts/2026-11-01/2026-11-01-range-dtmax-02.txt`: 38.3 s,
  383 valid range results, no sequence gaps, ages 0-4 ms. Its 296 disarmed telemetry rows have
  poll 4 ms; dtmax changes 10->11 ms just after RECOVERED at host 5.491 s, then stays 11 through
  the last disarmed row at 35.045 s. Angle fault -40.15 degrees at 35.072 s stops ordinary
  telemetry; RANGE continues to 38.305 s. No STALE, arm or reboot appears; all transmitted
  motion frames are zero. No printed dtmax is available after the final angle fault.

These observations support proceeding with supervised integration. They do not establish
FIFO sample age, added range-only latency, timeout-path timing, armed printing load or stopping
clearance. The 11 ms maximum is an observed disarmed service gap below the 25 ms stale threshold,
not a general safety bound. Gain changes are not indicated. Bad-echo/raw-pulse characterisation
remains incomplete and can be targeted if integration exposes a problem.

Earlier range evidence, retained without requiring repeat captures:
`sessions/artefacts/2026-10-31/range-first-pasted.txt` has 71 results (70 valid, initial
capture_error), boot/config limit 2000 and RANGE resuming after disarm, consistent with armed
acquisition. `sessions/artefacts/2026-10-31/range-500mm-moved-pasted.txt` has 264 valid results;
the operator moved the target. Selected seq 1539-1559 spans 489-507 mm, mean 500.14 mm.
`sessions/artefacts/2026-10-31/range-1000mm-pasted.txt` has 330 valid/four timeouts with later
valid returns; selected seq 2827-2952 median 1019 mm, mean 1024.78 mm. (That file is absent on
Ubuntu as of 2026-11-14, probably a MEGA gap; check the Windows copy before relying on it.) Operator judged accuracy
sufficient; no calibration change planned. Operator-confirmed target removal/return around 500 mm
in `sessions/artefacts/2026-10-31/range-target-loss-500mm-pasted.txt` has 351 valid/two early
timeouts, with repeated near 500 mm sections and other valid background returns. Removal does
not guarantee invalid sensing indoors. None of these captures establishes calibrated accuracy
or armed-sensing acceptance. A temporary host harness previously passed 30 range HAL assertions;
ARM syntax/format checks passed. GPIO/TIM5/ISR timing was not exercised by that harness.

**Stock sensor hookup retained for first disarmed bring-up; electrical compatibility unmeasured.**
User reported plugging the HC-SR04 directly into the YB-EST01-V2.0 board and asked to follow
Yahboom. Their [car tutorial](https://www.yahboom.net/study/SBR-STM32/12245/#hardware-connection)
explicitly specifies 5V/TRIG PA0/ECHO PA1/GND and direct installation, with no added divider.
The local `Yahboom-Self-Balancing-Car/Yahboom Downloads/YB-EST01-V2.0.pdf` schematic likewise
shows direct ECHO routing. PA1 is not marked 5 V tolerant in the
[STM32 datasheet](https://www.st.com/resource/en/datasheet/stm32f103rc.pdf#page=32); actual ECHO
high voltage/protection remains unmeasured and the discrepancy unexplained. The agent's divider
proposal was an extra precaution, not a Yahboom assembly requirement. Retain the documented stock
kit connection for the first restrained disarmed test; do not label voltage compliance verified
or extend that decision to arbitrary replacement modules. First range output does not establish
voltage compliance.

**C++23 build/test validation completed 2026-10-30; hardware smoke passed by operator report.**
`CMakeLists.txt` sets 23; generated host and firmware Ninja files contain `-std=gnu++23`.
Windows host and Ubuntu 24.04 Docker each passed 96/96 tests. Firmware linked with
text/data/bss **49140/140/2548 bytes**, identical to the pre-rebuild ELF size recorded that day.
Bare-metal syscall-stub linker warnings were supplied; whether they are new was not established.
After the transfer/flash instructions, the operator reported successful operation and supplied
`sessions/artefacts/2026-10-30/cpp23-smoke-pasted.txt`: moving/turn-command telemetry,
`poll=4`, operator DISARMED at host 60.558 s, then an angle fault at 62.306 s while disarmed.
The excerpt starts mid-run; BOOT/initialisation and programmer output are not included, although
the tool summary counts one BOOT. **Current source velocity integral limit is 2000, intentionally
increased as confirmed by the operator on 2026-10-31**, and the
excerpt's `i` exceeds 1000. Do not describe this as an isolated standard-only hardware comparison
or promote limit 2000 to the earlier limit 1000 acceptance. Full runtime configuration and the
timing of the limit change relative to the flashed image remain to be confirmed. C++23 is now
committed as `2ac728b`; limit 2000 and yaw feedforward source as `053de0d`. Commit existence
does not extend the earlier control acceptance. The subsequent range checkpoint is `e06e2de`;
range telemetry and the fresh-interval diagnostic are now committed as `df5827b`, and the
additional yaw tests as `2d5acd8`. These source checkpoints do not identify a flashed image.

**Radxa Dragon Q6A stack mounted 2026-10-17:** about +360 g on a ~1 kg car (Q6A/heatsink
179 g, power bank/cable 164 g, standoffs). With corrected motor plugs it balanced on the earlier
gains (`devlog/artefacts/2026-10-17-q6a-balance.txt`: untouched ±3.3°, holds +48/−174/+185 mm).
Cable-free operation works: car Type-C to Q6A USB (`/dev/balance_car` since 2026-11-27; was
`/dev/ttyUSB0`, ch341 built in), driving
through `tools/drive.py` over SSH, flashing through CH340 with `stm32flash` and the existing
Q6A `~/balance-car/flash.sh`.
Quit disarm is exercised; dropped-SSH-session disarm is written but not hardware-verified.
Workflow: `radxa/balance-car-README.md`. Full logs are on the Q6A; local evidence below is
labelled `*-pasted.txt` where supplied as terminal excerpts rather than complete remote files.

**Local flash-helper copy is damaged (2026-11-01).** `tools/flash.sh` is 52584 bytes of firmware
binary data, not a shell script; how it was overwritten is unknown. Do not upload it over the
working Q6A helper. The Q6A copy successfully flashed/verified 52656 bytes on 2026-11-01. Recover and
review the local script from that working copy or a verified backup before future helper
transfers; the documented direct `stm32flash` command remains an alternative. The firmware
binary and full diagnostic log transfers succeeded. No local helper repair was performed.

**Serial startup remains intermittent; communication restored for testing.** The completed
exit sequence `-rts,-dtr,dtr` is confirmed in the successful 2026-11-01 Q6A programmer output;
write/verify/reset succeeded. The local helper copy is damaged as noted above. The earlier
2026-10-21 recovery was not a complete fix; see
`devlog/artefacts/2026-10-21-limit-1000-flash-and-silent-start-excerpt.txt`.
On 2026-10-24 the first `tools/check-startup.py` hardware run received `RECOVERED` after 6.7 s,
but uptime was already 137.5 s: application alive, no demonstrated MCU reset. A later 30 s run
received zero characters; two reset-only bootloader attempts failed initialisation. Replacing
the cable/USB-C-to-A adapter setup preceded recovered telemetry. The operator suspects the
adapter, not isolated. Later ff=1 programming verified **49,280 bytes twice**, amid init
failures, followed by silence even in some upright captures and after restarting the Q6A.
Output returned following a reported full battery disconnect. Cause remains unknown;
NRST/BOOT0 levels are unmeasured. CH340 enumerated with the car switch off, so adapter presence
does not establish MCU power or a complete power cycle.

**Angle faults explain some silence, not all startup failures.** Regular telemetry stops after
the one-shot angle fault and resumes inside ±10°: +40.02° at host 15.297 s, `RECOVERED` +9.95°
at 16.526 s in the upright-link capture. Other silent attempts were upright by operator report.
Host `LINK UP`, local targets/key messages and programmer `Reset done.` do not establish
firmware acknowledgement. Evidence: `devlog/artefacts/2026-10-24-evidence-summary.md`,
`devlog/artefacts/2026-10-24-upright-link-check-pasted.txt`,
`devlog/artefacts/2026-10-24-yaw-ff1-flash-silent-pasted.txt` and
`devlog/artefacts/2026-10-24-yaw-ff1-startup-recovered-pasted.txt`.
On 2026-10-26 a physical reset with the receiver open captured genuine BOOT/IMU/MOTOR,
`CONFIG velocity_integral_limit=1000` and boot DISARMED. Explicit DTR=1/RTS=0 in
`tools/drive.py` restored output; closing/reopening also received continuing disarmed telemetry.
This is a practical improvement, not proof of reliable automatic reset or an isolated electrical
cause. NRST/BOOT0 remain unmeasured. Evidence: `sessions/2026-10-26.md` and its saved captures.

**Integral limit 1000 accepted for supervised development, with residual creep.** At balance
`(12240,94,0)` and velocity `(7000,35,1000)`, unchanged stack/firm rubber mats, zero-target
holds lasted 42.4 s and 26.4 s, with encoder-estimated mean backward drift 7.8 and 6.0 mm/s
(net 329 and 158 mm backward). User confirmed free balance throughout hold1. Repeat-hold
pitch −1.83°..+4.15°, integral +1000 in 41/263 rows (~16%), repeatedly unwinding. Residual
creep and a repeating fore/aft cycle remain; this is not stationary-balance acceptance.
Small pushes recovered freely in both directions, operator-confirmed without catching/support.
Separate ±50 mm/s reversal capture moved the requested way in 3/3 forward and 2/2 backward
holds, pitch −3.10°..+5.02°; initial start hesitated ~2.5 s, reversals ~0.1–1.2 s. All four
captures ended with acknowledged operator disarm; no armed reboot, `poll=4`. Evidence:
`devlog/artefacts/2026-10-24-limit1000-{hold1,hold2,push-recovery,reversal}-pasted.txt`.
Speeds use mean wheel counts, 6.27 counts/mm and nominal 100 ms telemetry windows, not
independent ground-distance measurements. Calculation windows and qualifications are in the
evidence summary above.

Historical comparison: 2026-10-21 limit 400 saturated windows averaged 91/97 mm/s backward;
limit 800 settled saturated windows averaged 27/25 (`i=800` throughout). Those selected windows
and the 2026-10-24 whole holds are different statistics, not a controlled percentage-improvement claim.
Evidence: `devlog/artefacts/2026-10-21-rollback-limit-{400,800}-pasted.txt`.
Earlier midpoint 1.0/2.0 trials worsened roll; balance ×1.4/midpoint −1 oscillated; single
balance-gain trials varied strongly (`devlog/artefacts/2026-10-17-q6a-bench2.txt`). Mixed floor/lift
capture is excluded: operator confirmed lifting while armed caused the sharp wheel-speed spikes.
Keep gains fixed during regressions; further integral increases need a new assessment.

**Stage 10 motion link: link accepted, floor closure open.** Plan:
`plans/2026-09-26-stage10-motion-command-link.md`, decisions accepted 2026-09-28.
Phases 0–6 done: parser/governor/ring `bdefdf3` (historical host 94/94), ISR ring `37b1ea4`,
main-loop glue/telemetry `9750828`, host tools. Bench covered every B7 row except hardware
receive error (`devlog/artefacts/2026-10-10-stage10-phase6-bench.txt`). Arrival order means
space then `a` in one pass arms. F1/F2 passed; F3/F4 stalls in
`devlog/artefacts/2026-10-10-stage10-phase7-hold.txt` were addressed by Stage 11 (closed
2026-10-17 at integral 400, 5/5 forward and 4/4 backward holds). At that image F5 passed:
`LINK LOST` at 250–251 ms, targets reached zero in ~0.3 s, balance continued; only ~25 mm/s
actual speed at pause. F6/F8 were weak, F7 not properly tested, F9 yaw partial/100 mm/s untried.
Historical evidence: `devlog/artefacts/2026-10-17-stage10-F5{,b,-F9}.txt`.

**2026-10-24 turn update: ff=1, cap 100 retained.** User added optional fourth yaw constructor
argument; feedforward uses the clamped target before the combined effort clamp. Default ff=0
preserves callers. Host build and **96/96 tests passed**, including two new feedforward tests.
`YawRateP(1,30,100,1)` floor capture demonstrated both turn directions up to ±30°/s and short
+50 mm/s/left-yaw motion, operator-confirmed. At forward target zero, aggregate mean yaw
was +2.4°/s at +10, +8.0°/s at +30 and −12.4°/s at −30. At +50/+30, ten rows averaged
+12.9°/s. Mixed windows include cycling/transients: direction/useful rotation demonstrated,
not accurate rate tracking or stationary in-place turns. Pitch −2.36°..+4.59°, peak |tr| 60
below cap 100, `poll=4`, acknowledged operator disarm, no armed fault/reboot. Evidence:
`devlog/artefacts/2026-10-24-yaw-ff1-left10-pasted.txt`. F6/F7 direction now demonstrated;
F8 left-curve evidence improved. Failure-path regression on this image remains open.

**Motion acceptance remains separate from ROS bring-up.** The 2026-11-01 52656-byte programming
verification and BOOT/config/dtmax capture establish the new range diagnostic image running
with integral limit 2000; every gain is not printed at runtime. The 2026-10-30 smoke excerpt and
the 2026-11-01 disarmed captures do not close the combined forward/right, return-to-zero or remaining
F9 rows. Repeat F2/F5 was deliberately deferred on 2026-10-26; optional physical cable pull
still needs a run/defer decision. Dropped-SSH-session disarm remains hardware-unverified.
Keep control settings fixed. Add command expiry, operator-loss and stop-path checks with the
ROS command/proximity feature trials; read-only ROS work need not wait for full Stage 10 closure.
The updated ROS integration plan above governs the new order. Passive range evidence is
sufficient to start that work; measured stopping clearance and useful range while balancing
remain to be established before accepting a proximity-stop demonstration. Onboard BLE remains
a fallback: UART5 PC12/PD2, reference 9600 baud, `YahBoom_BL`, FFE0/FFE1 verified with nRF Connect;
PC MediaTek GATT discovery hangs.

**C++23:** validation complete with the hardware-comparison qualification above;
`plans/2026-09-26-cpp23-migration.md`. Migration committed as `2ac728b`.
**Queued:** simulation/self-righting/open-source rebuild
(`plans/2026-09-28-simulation-self-righting-open-source-roadmap.md`, after Stage 10).

**Last documented control acceptance (2026-10-24).** Configuration:
`BalancePD(12240,94,0)`, `VelocityPI(7000,35,1000)`, `YawRateP(1,30,100,1)`, yaw target from
link, `mid_angle=0`, `DEADZONE=1300`. User reported build/flash; supplied programmer output
verifies a 49,280-byte binary followed by running turn telemetry. `i` reaches 1000 and `tr`
is consistent with ff=1. On 2026-10-26 a boot banner directly confirmed limit 1000, but not every
gain. Current source instead sets limit 2000, as qualified above; the boot print shares that
constant with the constructor. Current source (`9d50c94`) sets balance `(12240,94,3.5)`: `mid_angle` 3.5° for the
camera-loaded car, not yet built or flashed. The running image has `mid_angle` 4.0 (below). The
other settings remain those of `053de0d`: velocity `(7000,35,2000)`, yaw `(1,30,100,1)`.
Range telemetry (also enabled while armed in source) and the fresh-interval diagnostic are
committed as `df5827b`; additional yaw tests as `2d5acd8`. Historical Stage 11 remains closed
at the earlier `3a8e648` configuration, not the larger current limit. Battery cutoff off;
`FAULT_INJECT` absent. Governor unchanged:
±100 mm/s, ±30 deg/s, 200 mm/s², 60 deg/s², 250 ms. Latest full Windows host build/CTest
**148/148 passed (2026-11-07)**; latest saved Docker suite remains 96/96 (2026-10-30).
Ubuntu host build/CTest (`build-host-linux/`) **148/148** before and after the 2026-11-21 refactor;
**155/155** at `3c9884c` (2026-12-02); **166/166** at `1f72795` (2026-12-11).
Running image: `3ec0d3b` plus `mid_angle` 4.0 in an uncommitted `main.cpp`, built on Ubuntu in
`build-fw-linux/` (GCC 15.2.1, -O0), `firmware.bin` 52,680 bytes, SHA-256 `6aa3ab09bc24ed94…`, flashed
2026-11-21 through the Q6A. It is the only source state never committed: `9d50c94` has 3.5. The Q6A
keeps the earlier images `firmware-b5acd827.bin` (`3ec0d3b`, mid_angle 0, refactor accepted) and
`firmware-16747de9.bin` (`99f0050`).

## Closed milestones

| Milestone | Where | Evidence |
|---|---|---|
| Periodic health-row parser and host integration; 148/148 host tests | 2026-11-07, `886c1a6`; host tests only | `plans/2026-11-07-health-row-parsing.md` and its archived host CTest log |
| Explicit state-event parser and host integration; 141/141 host tests | 2026-11-06, `75ffffa`; PC tests only | `plans/2026-11-06-state-event-parsing.md` and its cited host CTest artefacts |
| Bounded line buffer and host integration; 124/124 host tests | 2026-11-06, `75ffffa`; PC tests only | `plans/2026-11-06-bounded-serial-line-buffer.md` and its cited host CTest artefacts |
| ROS-independent RANGE parser and host integration; 108/108 host tests | 2026-11-06, `5621495`; first core slice only | `sessions/2026-11-06.md` and its saved host CTest artefacts |
| C++23 build/test validation and reported hardware smoke | 2026-10-30, `2ac728b`; hardware comparison qualified by limit 2000 source | `sessions/2026-10-30.md` |
| Fresh-packet-gated control | `17f6a00` | |
| 1 kHz TIM2 monotonic clock behind `IMonotonicClock`; rate measured at 1.001 | `5da4125` | |
| Stage 2B stale-data motor shutdown — all four gates | verified on a clean image 2026-09-05 | |
| Stage 5 encoder-sign normalisation | `c8cec91` | |
| Stage 6 velocity P at `BalancePD(10200, 78, 0)` / `VelocityPI(7000, 0, 200)` | restrained, 2026-09-09 | |
| Encoder backlog drain on fault/recovery | `04eaa4b`, 2026-09-18 | `devlog/artefacts/2026-09-18-backlog-drain-verification.txt` |
| Intentional launch gate | `83dbde9` + `963ef8a`, 2026-09-22 | `devlog/artefacts/2026-09-22-launch-gate-verification.txt` |
| Stage 7 velocity integral at `VelocityPI(7000, 35, 200)` | `936fa90`, free balance 2026-09-24 | `devlog/artefacts/2026-09-24-stage7-ki35-limit200-verification.txt` |
| Stage 4b `mid_angle = 0.0f` | operator reconfirmed 2026-09-24 | |
| B7 hardware rows, 10/10 | 2026-09-24 | row 8: `devlog/artefacts/2026-09-24-b7-row8-stale-launch-gate.txt` |
| Stage 9 yaw-rate turn control at `YawRateP(1.0f, 30.0f, 100)` | `f70a916`, `7061dcd`, `7df5b64`, `ea01446`, 2026-09-26 | see below |
| Stage 11 velocity integral limit 200 → 400 for commanded drive | `VelocityPI(7000, 35, 400)`, floor 2026-10-17 | see below |

Original evidence for the safety pair: `devlog/artefacts/2026-09-12-stage7-integral-windup-and-fault-recovery.txt`.
Plans: `plans/2026-09-14-pre-free-balance-safety-pair.md`, then
`plans/2026-09-22-phase-d-to-first-free-balance.md`.

### Notes on closed items

**Launch gate.** An explicit disarmed/armed state; the car only drives after an operator `a` byte.
Before it, the firmware drove whenever the sample was fresh and `|angle| < 40`, so a lift capture
showed both motors at full PWM for 8.5 s with the wheels free. Verification: 11 arm transitions,
each preceded by an operator byte, none spurious, over 12 faults, 8 recoveries and 14 boots.
B7 row 1 (an `a` during boot is purged) first passed by operator report; it was captured on
hardware on 2026-10-10 (`devlog/artefacts/2026-10-10-stage10-phase6-bench.txt`, `a` at 12,155 ms
between `BOOT` and `DISARMED reason=boot`, no arm). B7 row 8
produced stale shutdown at exactly 25 ms, no restart for 17.2 s, and a later arm rejection.

**Encoder backlog drain.** Fault and stale branches returned before the encoder reads, so the first
read on recovery delivered the whole coast-down: a post-recovery command of 43402 against a 2600
clamp. Encoders are now read on every fresh sample, ahead of every gate. Verified n = 3.
Details in follow-up 1 of `plans/2026-09-05-stage5-encoder-signs-velocity.md`.

**Stage 7.** Only `Ki` changed, 0 → 35 (Yahboom's value), keeping the conservative integral limit
of 200 rather than Yahboom's 8000. The integral left the clamp, wheel speed returned to zero after
disturbances, no runaway or growing oscillation. Capture: 21.74 s, 218 rows, angle −8.39° to
+8.42°, peak |motor| 1040, `poll` 3–4 ms, 39/218 rows at the integral clamp.

**Stage 4b.** A clean but unrepeated 3.3° hand measurement, later attempts spread over 0–4°, and
Yahboom uses integer zero. The car balances and recovers at zero without the direction-dependent
convergence failure a bad midpoint would cause. Reopen only after an IMU or mass-layout change, or
if that signature appears. A capture that parks at a non-zero angle is not, by itself, a reason.

**Stage 9.** `TurnPD` replaced by `YawRateP(kp_pwm_per_dps, max_target_dps, max_effort)` in deg/s;
positive yaw is left/CCW, as measured. kp=1.0 cancels the yaw the ~10% stronger left motor adds
during every pitch recovery; kp=0.5 was too weak. A +15 deg/s pulse gave a slight left turn;
neither −15 pulse moved the parked car because the wheels were stalled, and the symmetry check was
waived. 68/68 host tests. Plan: `plans/2026-09-24-stage9-yaw-rate-turn-control.md`. Evidence:
`devlog/artefacts/2026-09-25-stage9-yaw-sign.txt` and
`2026-09-26-stage9-{phase4-plumbing,phase5-pulse,phase6-kp05,phase6-kp10,phase7-pos15,phase7-neg15,final}.txt`.

**Stage 11.** Only the integral limit changed, 200 → 400 (authority ±70 → ±140 counts); 800 was
not needed. At 200 with the wheels driven, 1/4 `w` and 1/1 `s` holds moved; in stalled holds the
integral pinned within ~0.4 s and a small lean cancelled it, wheels at rest for 42/44 rows. At 400,
over two runs, `w` 5/5 (+101 to +172 mm) and `s` 4/4 (−55 to −172 mm), wheels at rest in 1–12 rows
per hold. Untouched: −7…+37 mm, −3.8…+1.6°, integral clamped 8% of rows (35–63% at 200). Two pushes
(+11.7°, −11.9°) recovered in ~2 s with no growing oscillation. Arming transient similar to 200.
Accepted with these shortfalls: untouched was 16 s, not 20; holds were split across two runs; the
pack was not metered (Phase 0 waived by the operator). Plan:
`plans/2026-10-10-stage11-velocity-authority.md`. Evidence in `devlog/artefacts/`:
`2026-10-17-stage11-baseline-200.txt` (zero-target only; drive keys ignored in the VS Code
terminal), `2026-10-17-stage11-baseline-200b.txt` (limit 200 holds; the first limit-400 run is
appended from line 1744), `2026-10-17-stage11-baseline-400b.txt`, `2026-10-17-stage11-limit-400-gate.txt`.

## Open, by accepted risk

These were once listed as gates to free balancing and demonstrably were not. They still matter.

| Item | State | Reopen when |
|---|---|---|
| Stage 3 FIFO/backlog acquisition | FIFO depth and worst-case sample age unmeasured; `Imu::read()` discards the DMP `more` count. Earlier balancing at 199.6 Hz with 3–4 ms worst-case polls. Disarmed range/serial-load diagnostic observed max fresh-service interval 11 ms on 2026-11-01; armed row alone (no RANGE) 12 ms on 2026-11-14; armed row plus RANGE 17 ms on 2026-11-19; timeout-path load remains unmeasured. FIFO sample age is still unknown. | balance/timing trouble, added runtime load, or FIFO overflow — expose the `more` high-water mark before redesigning acquisition |
| Battery measurement and cutoff (D4) | Cutoff off. Same ADC scale and 4.03 divider as Yahboom, but Yahboom averages 50 readings over ~1 s where ours averages four immediate conversions; a filtering problem is plausible but unproven. 2026-10-10: ~7.5 V at run start but ~5.6 V straight after every disarm in later runs (2S pack, ~8.4 V full); one run with zero wheel motion at ±4800 commanded. 2026-10-17: `battery=` jumps between ~5.6 V and ~7.6 V within one 100 ms row, with the motors off, during disarmed tipping and after boot. Still not measured at the pack; Stage 11 Phase 0 was waived by the operator. **Supervised runs only.** | before any unattended use, or any independent sign of battery trouble |
| Reboot while armed | Two reboots while armed/driving: 2026-10-10 and 2026-10-17 at 30.55 s of the first limit 400 run (USB dropped, BOOT 1.2 s later, disarmed, then fell). Power loss was inferred, not electrically measured. On 2026-10-24 CH340 remained present with the switch off, so adapter presence cannot establish MCU power. No third armed reboot shown today; cause still unknown. | before a run where a fall would cause damage, or a third occurrence |
| Commanded-turn tracking | ff=1/cap 100 now demonstrated both directions and short combined left motion. At zero forward target, ±30°/s requests averaged +8.0/−12.4°/s across mixed windows; max absolute tr 60. Direction works, precise tracking remains weak. Keep gains/cap unchanged through remaining regressions. Earlier ff 16/cap 500 proposal is not the next accepted change. | after link-loss/combined-motion regression, if stronger or more accurate turning is required |
| Intermittent serial startup | 2026-10-26 receiver-open physical reset captured genuine BOOT/config. Explicit drive-tool DTR/RTS settings restored output and reopening received telemetry. Automatic startup reliability and electrical cause remain unresolved; no pin measurements. See Now. | any recurrence; establish supported upright RX before arming, power off before handling when disarm is unacknowledged |
| Top mass offset (camera, lidar) | Temporary taped camera shifted the balance point ~3.5° and left a standing velocity integral (+728 mean, 1905/2000 peak while driving); inference: less headroom one way, possible creep or asymmetric stopping. `mid_angle` 4.0 corrected it before the lidar; the lidar (2026-11-27, highest item, off-centre) adds unmeasured mass on top. | 2026-12-19 hold: pitch 0.31°, standing `i` −1304, reaching −1966 of 2000. Little headroom one way; decide on a `mid_angle` change before longer or faster runs |
| Car link re-enumeration with the camera | `/dev/ttyUSB0` was recreated the minute the camera was first plugged into the Q6A; unknown whether the car cable was moved. Streaming did not recreate it. Naming is fixed since 2026-11-27 (`/dev/balance_car`); a re-enumeration still drops an open link. | before driving with both attached: hot-plug the camera with drive.py watching, disarmed |
| Wheels stalled between the dead-zone offset and breakaway | Inference from 2026-10-17 telemetry, not a direct measurement: wheels stay at rest with commands of ≈1450–1600 PWM after the 1300 offset, so the integral cannot unwind and the car can stand on powered, stalled motors (9 s at ≈1450 in F5). **Raising `DEADZONE` to 1500 made balance oscillate within 0.5 s** (`bal` ±1800–2000 at ~3–5 Hz, `devlog/artefacts/2026-10-17-deadzone-1500.txt`); reverted. | stalls return on the wireless image, or a breakaway measurement is wanted |

**Lean versus creep.** On the earlier chassis, `Ki=4` crept backwards with the velocity integral
pinned at +200; `Ki=35` returned to stationary balance but still settled at non-zero angles.
The added stack has residual creep at `Ki=35` even with accepted limit 1000 (above). Cable tug,
centre-of-mass offset and closed-loop error are indistinguishable from lean alone. `enc_l`/`enc_r`
tell a stationary lean from creep.
