# Current build verification

On December 3, 2026 the desktop game and both test executables compiled on Debian 13 x86-64 with GCC 14.2.0, CMake 4.5.1, raylib 5.5 and `-std=c++17 -Wall -Wextra -Wpedantic`. The compiler emitted no warnings.

- CTest passed the core suite with 1,134 checks, including 480 simulated orders, scoop permutations, duplicate counts, rare penalties and wallet limits.
- The graphical suite passed 153 checks under Xvfb with software OpenGL. It loaded all six supplied textures, placed toppings, checked a moved blueberry in a rendered image, painted a drizzle stroke, cleared the sundae, and checked ticket layout, click-to-reveal, and the patience countdown after docking. Tests also cover the drizzle gate, patience expiry, relative visitor odds, rare-arrival reset, and saving the odds.
- The built game passed its smoke launch from outside the project directory and loaded all six scoop PNGs from its packaged assets.
- Native macOS and Windows builds and hardware cursor behavior on those platforms are unverified.

## Earlier build records

# Prototype validation

Checked December 2, 2026.

| Check | Result |
| --- | --- |
| C++17 compile with GCC 14.2 and `-Wall -Wextra -Wpedantic` | Passed; no warnings in the final direct build |
| CMake engine-only configure/build/CTest | Passed |
| CMake desktop configure/build using raylib 5.5 | Passed |
| Core test suite | 733 checks passed, including 400 simulated orders |
| UI integration suite | 26 checks passed |
| Native graphical launch | Passed on Linux with a virtual X display and software OpenGL |
| Working-directory-independent font lookup | Passed from outside the source folder with built assets |
| Visual inspection | Home, quiz, study editor, scoop station, upgrade shop, and feedback screens inspected |
| macOS execution | Not tested in this Linux environment |
| Windows execution | Not tested in this Linux environment |
| Optional GitHub Actions workflow | Supplied, not run |
| Direct Quizlet URL/account integration | Not implemented; exported-text import is implemented |

Core coverage includes shuffled answer mapping, malformed imports, duplicate answers, BOM and CRLF handling, generated Quizlet distractors, forbidden state transitions, wrong-answer penalties, order matching, duplicate action prevention, zero-coin behavior, affordability, permanent purchases, unlock-aware orders, five-customer days, and save round trips with Unicode/quotes/tabs/newlines.

UI checks exercise the actual screen handlers with an isolated profile: invalid and valid question creation, unsaved-draft protection, import preview and acceptance, correct/incorrect quiz answers, recipe construction, serving, day completion, buying an upgrade, and long-card rendering. They do not simulate operating-system clipboard/caret behavior or replace target-platform testing.

The desktop build here used the official prebuilt Linux raylib 5.5 library. The default Mac/Windows CMake path downloads the pinned raylib source archive. That source archive's SHA-256 is verified by CMake. Its native Mac/Windows compilation remains unverified here.

## Cursor fix — December 3, 2026

Removed per-frame OS cursor resets. Hover handlers now record the intended cursor, and the main loop calls SetMouseCursor only when the resolved shape changes. Updated source passes C++17 syntax checking with warnings enabled and all 733 core checks. Mac visual verification of this fix remains pending.

## Customer interaction update

C++17 syntax checking and all 733 core checks passed. Headless interaction checks passed for intro dismissal, quiz/incomplete-recipe drag blocking, pickup, outside-drop cancellation, successful serving, bounce timing and duplicate-release protection. Matching cases were added to the display-dependent UI suite. Visual verification of this update on Mac remains pending.

## Order-taking and receipt update

Desktop compilation passed. All 889 core checks (400 simulated orders), 39 graphical UI checks, and targeted headless checks of dialogue timing, receipt locking/docking, cancelled drops, plain recipes, and duplicate-payment prevention passed. Order-taking and workstation screenshots were visually inspected on Linux. Mac validation remains pending.

## Ticket holder and multiple-topping update

C++17 warning-enabled compilation passed. All 871 core checks (400 simulated orders) and 46 graphical UI checks passed. The UI checks include rejecting receipt drops in the preparation area, accepting the holder, automatic plain state, multiple toppings, repeated-click persistence, and clearing. A large receipt with two scoops, all three toppings, and drizzle was visually inspected on Linux. Mac verification remains pending. The variable core check count depends on how many simulated orders are plain.

## Expanded shop

854 core checks and 46 UI checks passed on Linux, including old save migration and rejecting a wrong sauce. Visually inspected a named receipt and decorated double scoop. Mac and Windows unverified.

Names, ten study sets, containers and rare visitors: 858 engine checks and 58 graphical checks passed on Linux. Tests include a 2,501-question save, ten sets, correct rare tips and wrong-container rejection.

Six-question schedules and triple scoops: 1,057 gameplay checks including 480 simulated orders and 62 graphical UI checks passed on Linux. Tests cover a 24-card cycle across eight days, saved scheduling, price bounds, and rare tips.

## Seaside parlor visual redesign

- Added original illustrated 2D seaside parlor backdrop (`assets/art/bg_parlor.png`) and eight distinct animal sprites (`assets/art/animal_0_maple.png` through `assets/art/animal_7_sprinkles.png`), including Zip the narwhal's flippers/tusk and Sprinkles the unicorn's rainbow mane/horn, with warm-outlined procedural fallbacks.
- Upgraded `src/main.cpp` with painted wooden counter, frosted glass topping/flavor case, handwritten-style flavor tags, brushed metal receipt clip, and detailed flavor/topping/drizzle/vessel rendering (including bottom-scoop decorations and lowered 3-scoop headroom below the docked receipt).
- Updated outdated test label in `tests/core_tests.cpp` (`"base order pays eighteen"` -> `"order payout matches pricing formula"`).
- **Tested on Linux (GCC 12.2, `-std=c++17 -Wall -Wextra -Wpedantic`):**
  - `tests/core_tests.cpp`: compiled cleanly with zero warnings; **1,057 checks passed** (including 480 simulated orders).
  - `src/main.cpp` and `tests/ui_tests.cpp`: compiled cleanly with zero warnings against a local raylib 5.5 header stub; **62 UI checks passed** headlessly.
- **Not tested in this environment:** Native macOS, Windows, and real-OpenGL raylib linking/rendering were not executed because `cmake` and `raylib` are not installed in this Linux sandbox. Existing `CMakeLists.txt`, `build-mac.command`, and `build-windows.bat` workflows are preserved unchanged so existing `build/` folders can be reused.


Audio integration passed on Linux with virtual audio output, including clip loading, voice selection, stopping speech on skip, and the quiz button cue.

The background music loaded as a looping stream on a Linux virtual audio output. UI checks covered popup access, independent levels, gradual music fades, and saved settings.

Tested wrong-answer, wrong-order, and successful-delivery cues and welcome-sign width on Linux.

The current build passed the TSV review flow, two-column input rejection, and Home/Resume checks for live orders and docked tickets.

Verified that Select chooses the set for orders and that Edit can change another set independently.
