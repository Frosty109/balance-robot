---
name: walkthrough
description: Write the walkthrough file for a larger code change, explaining how it works, where each piece goes and the syntax it uses, so the user can read it while typing the change. Use when a change adds a class, function, message or node, touches more than one file, or runs past about 20 lines; when the user asks for a walkthrough; or when the user explicitly invokes /walkthrough.
---

<!-- Generated from .agents/skills/walkthrough/SKILL.md by .agents/sync-claude-skills.sh. Edit the source. -->

# Change walkthrough

The user is learning embedded C++ and ROS 2 from this project and types most changes from chat
snippets. Snippets in chat stay focused, one step at a time, with the reasoning. A larger change
also gets a walkthrough file that explains in more depth how it works and the syntax it uses.

## When

- Write one when a change adds a class, function, message or node, touches more than one file, or
  runs past about 20 lines. Skip single-value tweaks (a gain, a constant), one-line fixes and
  cosmetic changes.
- It covers changes the user types and changes the agent makes (`isaac/`, workflow scripts in
  `tools/`, or work the user has explicitly handed over).
- Write it alongside the chat snippets, so the user can read it while typing. If this change
  already has a walkthrough, update it instead of starting another.

## Steps

1. Read every file the change touches first, so line numbers and anchors are current.
2. Write `walkthroughs/YYYY-MM-DD-<slug>.md` (Mermaid renders in a Markdown preview) with the
   layout below. The chat message gives the snippets as usual, plus the file's link.
3. Run `sh tools/sync-vault.sh`, so the vault holds every walkthrough before any is pruned.
4. Keep at most 10 in the repo: `ls walkthroughs/*.md | sort | head -n -10 | xargs -r rm`. The
   vault copy is never deleted, so it keeps the full history.
5. After the user types the change, review the diff against the walkthrough. Fix the walkthrough
   where the agreed code changed, point each `**In the file:**` link at where the new code now
   sits (keep the heading's before-change numbers), and add measured results (build, tests, bench) to "How to test
   it", marked as measured.
6. Move durable concepts into `learning/` with the `learning` skill.

## Placing code the user will type

The same rules apply to chat snippets and to walkthroughs.

- Name the file and the place by line number: "between lines 87 and 88".
- Directly under each insertion's heading, link the place: `**In the file:**
  [bridge_node.cpp, line 87](../ros2/src/balance_car_bridge/src/bridge_node.cpp#L87)`, relative to
  `walkthroughs/`, with `#L87-L95` for a range. Check each link points at the line it names.
- Show the existing lines before and after, each marked `// existing, line N`, with the anchor
  comment one space after the code and never padded (padding leaves trailing spaces when typed).
- Wrap the new code in `// ===== NEW CODE STARTS =====` and `// ===== NEW CODE ENDS =====`, and
  say not to type the markers.
- Order several insertions in one file bottom-up, so each one leaves the line numbers above it
  valid. State the file's length before and after.

## Layout

1. **What the change does** for the car or the operator, in one or two sentences.
2. **Why this method:** the problem, the chosen approach against the rejected ones, and brief
   related robotics concepts where they help (fail-safe state, watchdogs, dead-man switch, defence
   in depth). Give the reason for any choice that isn't obvious from the code here too.
3. **What to read most closely:** the two or three places where understanding matters most, and
   why, each pointing at the section below that covers it.
4. When the change spans more than one layer, a small **Mermaid diagram**: the files grouped by
   layer, or a frame or call as a sequence (for example, a key press through `drive.py`, the
   serial link, `motion_link` and the control loop). Label nodes with file and function names,
   and quote labels that contain punctuation.
5. **Each file**, under a heading with the file's path and a `**File:**` link to it, in architecture order (`src/pid` and `src/app`, `hal/interface`, `hal/stm32` or
   `hal/sim`, `bsp`, `ros2/` packages, `tests/`, then records), as:
   - **Summary:** in plain words, what the file does, what the change does, and how it fits with
     the files around it: what calls it, what it calls, and which side of the HAL it sits on.
   - **Code:** the main section of the change as it should end up, usually 5 to 20 lines, placed
     as above. Trim with `// ...` rather than paraphrase. Skip it for one-line or cosmetic changes.
   - **Syntax:** the main constructs in that code (C++ language and standard library, CMake,
     GoogleTest, rclcpp and colcon, STM32 FWLib registers), one line each on what it does there.
     Explain each construct once per walkthrough; after that, just name it.
   - **Example:** where the file transforms data, a small concrete input (a telemetry line, a `$M`
     frame, a sensor reading, function arguments) and the output it produces.
6. **Check your understanding:** three to five questions whose answers are in the code or this
   walkthrough, for the user to answer after typing and before testing. Favour the ones that
   catch a wrong mental model: what happens on a path the code does not cover, why a rejected
   alternative fails, what a line would do if moved. Put the answers in a collapsed
   `<details>` block at the end of the section.
7. **How to test it:** the host tests, the firmware build and size check, and for
   physical-control changes the restrained test, what to measure and the pass criteria. Mark
   which expectations are measured and which are inferred.

The summary leads; code, syntax and examples support it and don't become a tutorial.
