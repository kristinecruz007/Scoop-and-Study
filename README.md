# Scoop & Study

A cozy, original C++ desktop study game: animal customers visit your ice cream shop, and your own multiple-choice questions unlock their orders.

## Play the assignment

[Watch the 25-second gameplay demo](demo/gameplay.mp4). It shows a new shop taking a customer's order, answering a study question, docking the receipt, building a sundae and serving it.

**Windows 10 or 11 (x64).** Download the repository using **Code → Download ZIP**, extract it fully, and double-click **ScoopAndStudy.exe**. Keep the `assets` folder beside the executable. The packaged game includes raylib and uses the Windows Universal CRT.

**macOS.** Extract the repository and run **build-mac.command**. The prerequisites and Terminal instructions appear below.

New players start at the naming screen on Day 1 with 25 coins, starter ingredients, and an empty study notebook. Choose **Try the math demo** on Home for a quick first order. Each player’s progress is stored in their own operating-system profile. The demo recording used an isolated session.

## What you can play

- Write, edit, and delete questions in the study notebook. Each question has four supplied choices, one correct answer, and an optional explanation.
- Paste multiple-choice TSV and review the supplied choices.
- Meet six original animal customers in a pastel ice cream shop.
- Answer a shuffled question before building each order. Choices shuffle too.
- A wrong answer blocks that order, costs up to five coins for a standard customer or thirty for a rare customer, and shows the correct answer and explanation. Missed cards return to the study rotation.
- A correct answer opens the scoop station. Click flavors in any stacking order, place toppings, and paint the requested drizzle. Select **Hand / move** to drag the finished sundae to the customer.
- Earn coins, buy permanent ingredients, and unlock double scoops and a drizzle timing game.
- Play six customers per day. There is no timer on study questions.
- Keep your study set, coins, upgrades, and lifetime totals between launches.
- Try a small math set covering logarithms, trigonometry, domains, and derivatives from the welcome screen.

The characters and shop graphics are original procedural drawings. The project does not contain Papa's Freezeria or Animal Crossing assets.

## Build on Mac

You need Apple's Command Line Tools and CMake 3.20 or later. A first build needs internet access to download raylib; normal play is offline.

1. Extract this ZIP to a writable folder.
2. If you do not have Apple's compiler, run `xcode-select --install` in Terminal and complete Apple's installation.
3. Install [CMake](https://cmake.org/download/). If you already use Homebrew, `brew install cmake` is another option. Ensure `cmake` works from Terminal.
4. Double-click `build-mac.command`. If your unzip tool did not preserve its executable permission, open Terminal in the extracted folder and run `bash build-mac.command`.

The script compiles the project, runs the game-logic tests, and opens `build/ScoopAndStudy.app`. You can move that finished app to Applications; its fonts are included inside the app bundle. It builds for the architecture of the Mac used to compile it.

Equivalent Terminal commands:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
open build/ScoopAndStudy.app
```

## Build on Windows

1. Install Visual Studio 2022 or its Build Tools with **Desktop development with C++**, including the Windows SDK.
2. Install [CMake](https://cmake.org/download/) and enable its PATH option, or use the CMake bundled with Visual Studio from a Developer Command Prompt.
3. Extract this ZIP, then double-click `build-windows.bat`.

The script builds a 64-bit program, runs the game-logic tests, and launches `build\Release\ScoopAndStudy.exe`. Keep the adjacent `assets` folder with the executable when moving it. The build uses the static Microsoft C runtime.

Equivalent commands in a Visual Studio Developer Command Prompt:

```bat
cmake -S . -B build -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
build\Release\ScoopAndStudy.exe
```

The included GitHub Actions workflow can also build Mac and Windows artifacts if you place the project in your own repository. No repository has been created or workflow run for you. The Mac artifact is unsigned and not notarized.

## Your first session

1. Choose **Create a study set**. Name it, enter a question and four answers, and select the circle beside the correct answer. Add an explanation if helpful.
2. Choose **Save question**, then **+ New question** to add more. Save or discard an unfinished draft before navigating elsewhere.
3. Return to the shop and choose **Open the shop**.
4. Watch the customer dialogue and receipt appear, then choose **Answer the question**. You can click an answer or press **1–4**. Long cards scroll with the mouse wheel.
5. After a correct answer, drag the receipt into the ticket holder above the preparation area. Choose the scoops, then add any requested toppings. Every sundae starts plain; no topping selection is needed for a plain order. Drag the completed sundae onto the customer to serve. A double-scoop order takes two flavor selections; **Clear sundae** starts the recipe over.
6. After six customers, visit **Shop upgrades** or play another day.

Text fields support typing, Backspace, Ctrl/Cmd+A, Ctrl/Cmd+C/X/V, and Tab between editor fields. They use a simple end-of-text cursor; click-to-place caret, undo, and advanced equation editing are not implemented. Paste plain text such as `sin^2(x) + cos^2(x) = 1`. The bundled fonts cover Latin text, Greek, and common mathematical symbols, not all writing systems.

## Import a multiple-choice study set

In the notebook choose **Import questions**. Paste text or drop a `.tsv` / `.txt` file onto the import screen.

Each line contains six required fields separated by actual tab characters:

| Question | A | B | C | D | Correct |
| --- | --- | --- | --- | --- | --- |
| What is 2 + 2? | 3 | 4 | 5 | 6 | B |

A seventh field can contain an explanation. The file in `examples/math-multiple-choice.tsv` demonstrates the exact format. Spreadsheet columns exported as tab-separated text work well.

- The optional header is `question`, `A`, `B`, `C`, `D`, `correct`, `explanation`.
- Correct keys are A–D, case insensitive. They refer to the imported choice order; gameplay handles later shuffling.
- Every question must have four nonempty, distinct choices.
- The importer reports malformed rows and leaves the existing set intact. It does not partially import a broken file.
- Preview first, then select **Add reviewed questions**. This appends to the current notebook. Edit any imported card in the notebook afterward.
- Do not put tabs or line breaks inside an individual TSV field. Study sets have no fixed question-count limit. Capacity depends on available memory and storage.

## Economy and unlocks

You begin with 25 coins, vanilla and chocolate ice cream, and sprinkles. At zero coins the shop stays open. If a penalty takes the balance below zero, the shop closes. Reopen with 25 coins to keep your name, study sets and upgrades.

| Action | Coins |
| --- | ---: |
| Wrong study answer, standard customer | −5 |
| Base order | 10 |
| Each extra scoop | +3 |
| Each topping | +2 |
| Drizzle | +2 (+3 for perfect timing) |
| Maximum order payment | 25 |
| Correct rare order | +50 separate tip |
| Wrong rare order or rare study answer | −30 |
| Wrong standard recipe after a correct answer | −3 |

| Permanent upgrade | Cost | Effect |
| --- | ---: | --- |
| Raspberries | 35 | New topping |
| Blueberries | 50 | New topping |
| Strawberry scoop | 65 | New flavor |
| Mint Chocolate Chip | 80 | New flavor |
| Triple-scoop stand | 150 | Some future orders request three scoops |
| Double-scoop stand | 110 | Some future orders request two scoops |
| Chocolate Chips | 55 | New topping |
| Cookies and Cream | 90 | New flavor |
| Cookie Monster | 100 | New flavor |
| Condensed Milk | 120 | New drizzle |
| Honey | 100 | New drizzle |
| Hot Fudge | 140 | Some future orders include a timing minigame |

After a feature is unlocked it appears randomly in future orders, not necessarily in the next order. Upgrades are purchased between days. Ingredients are permanent menu additions, with no consumable stock management in this prototype.

## Saves and privacy

The game has up to ten study sets and one local shop profile. It makes no network calls during play. CMake fetches raylib only during initial build when a suitable installation is not already present.

Save locations:

- Mac: `~/Library/Application Support/ScoopAndStudy/progress.scoop`
- Windows: `%APPDATA%\ScoopAndStudy\progress.scoop`
- Linux: `$XDG_DATA_HOME/scoop-and-study/progress.scoop`, or `~/.local/share/scoop-and-study/progress.scoop`

A `.bak` copy of the preceding save is kept. The save is readable text, not encrypted. Keep it private if your questions contain private information. To reset your shop, close the game and move the save file elsewhere. To recover a backup, close the game and copy `progress.scoop.bak` to `progress.scoop`.

Unreadable saves are left untouched, and saving is disabled for that session with a visible notice. Mid-order state and the current day's question queue do not resume after closing; saved coins, upgrades, completed days, study questions, and lifetime totals do. An unsaved question draft does not persist.

## Project structure

| File | Purpose |
| --- | --- |
| `src/game.hpp` | Question validation, imports, quiz/order state machine, currency, upgrades, and save serialization; standard C++ only |
| `src/main.cpp` | raylib desktop interface, original vector characters, notebook, scoop station, and persistence paths |
| `tests/core_tests.cpp` | Automated import, economy, unlock, state transition, and save tests |
| `tests/ui_tests.cpp` | Display-dependent integration test of actual interface handlers in an isolated profile |
| `CMakeLists.txt` | Native build and raylib dependency setup |
| `examples/` | Ready-to-import study sets |
| `assets/` | Open Sans fonts and third-party notices |
| `.github/workflows/build.yml` | Optional Mac/Windows build workflow |

To test the engine without downloading raylib:

```sh
cmake -S . -B build-core -DSCOOP_BUILD_GAME=OFF
cmake --build build-core --config Release
ctest --test-dir build-core -C Release --output-on-failure
```

To build the optional GUI integration test, run `cmake --build build --config Release --target scoop_ui_tests`, then run the resulting executable **from the project root** so it can find `assets/`. It needs a graphical display and does not use your actual save.

## Validation and current scope

The C++ source was compiled and the desktop UI exercised on Linux using raylib 5.5 and a virtual display. Core tests include 480 simulated orders, invalid imports, blocked actions, coin boundaries, permanent unlocks, and Unicode save round trips. See `VALIDATION.md` for the final check results.

Mac and Windows build configurations are supplied but have not been executed on those operating systems in this environment. The repository includes an unsigned Windows x64 executable.

This is a playable first prototype. Drag-and-drop ingredient scooping, cloud saves and customer queues are not implemented. Good next additions would be a proper text editor widget, improved character animation, and review scheduling that persists across sessions.

## Customer interaction update

The introductory customer hint disappears permanently after the first answered question. Customers stand behind a waist-high counter during questions and sundae-making. Pick up a completed sundae and release it over the customer or their counter to serve. Dropping elsewhere returns it without a penalty. Correct orders trigger three happy bounces. Serving is drag-only; the instruction is not a button. The previous cursor fix is included.

Customer dialogue appears as the receipt is written. The recipe station stays locked until a correct answer and a receipt drop into the ticket holder. Plain orders request no toppings and no drizzle. A receipt dropped elsewhere returns to its starting location.

## Ticket holder and multiple toppings

Drop the receipt into the separate holder above the preparation area. The larger docked receipt stays readable above the lowered sundae. Toppings accumulate: sprinkles, raspberries and blueberries can be combined. Clicking an added topping never removes it; Clear sundae removes the entire recipe so you can start over. Customers request combinations only from unlocked ingredients. Each topping adds 2 coins to a correctly served order.

Select a topping and click the sundae to place it. Select a sauce and press **Stop spoon** in the green zone. A miss lets you retry. When **Perfect!** appears, hold and drag to paint the sauce. To serve, select **Hand / move** and drag the sundae to the customer. The 50-second patience timer starts when the receipt lands in the workstation holder. Customers move their mouths while speaking. Click during dialogue to reveal the full order and receipt, then choose **Answer the question** when ready. Existing drizzle stations unlock Hot Fudge. Older game versions cannot read the new save format.

At first launch, enter your shop and player names, or accept the defaults. Open Study sets to create, select, edit, or delete a set. The selected set is used for play. Equipment now offers waffle cones (45 coins) and paper cups (30 coins). Select the requested container before serving. Zip and Sprinkles share a base 10% chance equally and tip 50 extra coins on correct orders. Each correct serve multiplies the current chance by 1.10 (up to 100%). A missed question, incorrect serve, or patience timeout multiplies it by 0.80. A rare arrival resets it to 10% before that visit is scored. Running out of patience ends the order without payment. First visits are introduced and remembered. Save version 5 stores rare visitor odds and reads versions 1 through 4.

Each shift has six questions. Each set records answers independently. The first two shifts introduce up to twelve distinct questions. From the third shift, three older questions and three new questions are scheduled when available. If new questions run out, remaining reviews fill the shift. Correct and incorrect answers both count. A fresh cycle begins only after every card has two answers. Small sets repeat as needed. Each answer is saved, even if the game closes before the end of the shift. Historical saves begin fresh schedules.

## Sound effects

Temmie accompanies regular customer dialogue and Toriel accompanies Zip and Sprinkles. Revealing the full order stops the voice. Opening the shop plays Bling, entering the quiz plays Blip Bleep, selecting an ingredient plays Double Knock, and a correct answer plays Zip Zap. The included clips use PCM WAV for desktop playback.

The full background track loops continuously. Shop Upgrades and Study Sets (including editing and importing cards) fade the music to 48% of your chosen level. Open **Volume** on any screen to adjust Music or SFX independently. SFX includes character voices. Both sliders support mute at 0% and their settings are saved.

Whistle plays for an incorrect quiz answer or an incorrectly served order. Correctly serving an order plays Yay Roblox. Both follow the SFX slider.

Use **Home** during an order and **Resume order** to return during the same session. Patience pauses while away. Switching sets or changing the active questions ends the paused shift.

In Study Sets, **Select** chooses the questions for your orders and returns you home. **Edit** opens that set’s notebook independently of your selection.
