# Tickets — Phase 8 to 9

React Native app, course extras, evaluation study.

---

## Phase 8 — Mobile app

### T-080 — App skeleton, bridge, and types

**Depends on:** T-072
**Files:** `app/src/types.ts`, `app/src/compiler/bridge.ts`, `app/App.tsx`

**Prompt:**
> Create the React Native app (TypeScript template). Copy `build/bnlang.js` into `app/src/compiler/`.
>
> Write `app/src/types.ts` mirroring the JSON schema in TRD 7.1 exactly. Put `// KEEP IN SYNC WITH compiler/src/json_out.c` at the top.
>
> Write `bridge.ts` exactly as in TRD section 10, including the `finally` block that frees the pointer. Export `initCompiler()` and `compile(source, stdinData?)`.
>
> Set up navigation with swipeable tabs: Editor, Output, C Code. Put Stages, Reference and Files behind a menu.
>
> Call `initCompiler()` once at app start behind a splash screen. Do not call it on first Run — instantiation takes a few hundred ms and would make the first compile feel broken.
>
> Add a script to `package.json`: `"sync-compiler": "cp ../build/bnlang.js src/compiler/"`.

**Acceptance criteria:**
- [ ] App launches on a real Android device
- [ ] `compile()` returns a parsed `CompileResult`
- [ ] Pointer is freed even when `JSON.parse` throws
- [ ] `types.ts` matches the C schema field for field

**Manual test:**
```bash
cd app && npm run sync-compiler && npx react-native run-android
```
Add a temporary button that calls `compile('dekhao("hi");')` and logs the result.
```bash
npx react-native log-android
```
Expected: the full JSON object appears in the log with `ok: true` and correct `c_code`.

Then compare the two files side by side:
```bash
grep -o '"[a-z_]*":' compiler/src/json_out.c | sort -u
grep -o '^  [a-zA-Z]*' app/src/types.ts | sort -u
```
Every field must appear in both. Drift here causes silent `undefined` at runtime.

---

### T-081 — Editor screen

**Depends on:** T-080
**Files:** `app/src/screens/EditorScreen.tsx`, `app/src/components/CodeEditor.tsx`, `app/src/components/SymbolToolbar.tsx`

**Prompt:**
> Build the code editor.
>
> - Monospace font, line numbers in a fixed-width gutter that scrolls with the text.
> - `autoCorrect={false}`, `autoCapitalize="none"`, `spellCheck={false}`. Android autocorrect will silently rewrite `jodi` and the user will not understand why nothing works. This is not optional.
> - **Symbol toolbar** above the keyboard with one-tap insert for `{ } ( ) ; " = < > + -`. Horizontally scrollable. Inserting at the cursor, not appending.
> - Auto-indent: on Enter, copy the leading whitespace of the current line, and add one level if it ended with `{`.
> - Large Run button, always visible, not hidden behind the keyboard.

**Acceptance criteria:**
- [ ] Line numbers stay aligned with text while scrolling
- [ ] Autocorrect does not modify typed keywords
- [ ] Symbol toolbar inserts at the cursor position
- [ ] Run button reachable with the keyboard open

**Manual test:** on a real phone, not an emulator.
1. Type `shongkha x = 5;` using only the symbol toolbar for `=` and `;`. Both must land at the cursor.
2. Type `jodi (x > 3) {` then press Enter. Expected: cursor indented 4 spaces.
3. Type a 60-line program and scroll. Line numbers must stay aligned. Misalignment on scroll is the most common bug here.
4. Type `jodi` and check the phone did not autocorrect it to "Jodi" or "hoodie".
5. With the keyboard open, confirm you can still tap Run.

Test on a small screen (5 inch) too. The toolbar plus keyboard eats a lot of vertical space.

---

### T-082 — Run, output, and error list

**Depends on:** T-081
**Files:** `app/src/screens/OutputScreen.tsx`, `app/src/components/ErrorList.tsx`

**Prompt:**
> Wire the Run button to `compile()`.
>
> On success: switch to the Output tab and show `result.output` in a monospace scrollable view.
>
> On failure: show the error list. Each row shows the line number badge, the Bangalish message, and the suggestion in smaller text below it. Tapping a row switches to the Editor tab, scrolls to that line, and highlights it for about 2 seconds.
>
> If the program contains `nao`, show an input field before running and pass its contents as `stdinData`.
>
> Show a spinner if compilation takes over 200 ms. It normally will not, but a long program on a slow phone should not look frozen.

**Acceptance criteria:**
- [ ] Successful run shows output
- [ ] Failed run shows all errors, not just the first
- [ ] Tapping an error jumps to the correct line
- [ ] `nao` programs prompt for input

**Manual test:** on device.
1. Run the hello example. Expected: output appears, no errors.
2. Delete a semicolon and run. Expected: one error with correct line, and the code is not lost.
3. Introduce 3 separate errors. Expected: 3 rows.
4. Tap the third one. Expected: editor opens, scrolled to that line, highlighted.
5. Run `/tmp/in.bnl` style program with `nao`. Expected: input prompt appears first.
6. Run 30 times in a row without restarting the app. Expected: still works, no slowdown. This is where a missed `reset_all` shows up.

---

### T-083 — C code view

**Depends on:** T-082
**Files:** `app/src/screens/CCodeScreen.tsx`, `app/src/components/SideBySide.tsx`

**Prompt:**
> Show `result.c_code` read-only in monospace with line numbers and C syntax highlighting. Add a Copy button that copies to clipboard and shows a brief confirmation.
>
> On tablets or landscape, show BNLang and C side by side. On phone portrait, they are separate swipeable tabs.
>
> If the last compile failed, show the previous successful C code greyed out with a note, rather than a blank screen. A blank panel makes the student think the feature is broken.

**Acceptance criteria:**
- [ ] C code displays with correct indentation
- [ ] Copy puts valid C on the clipboard
- [ ] Landscape shows both panes
- [ ] Failed compile does not blank the panel

**Manual test:**
1. Write a program with nested if inside a loop. Compile. Check the C indentation matches what `./build/bnlangc` produced on desktop.
2. Tap Copy, paste into a notes app, confirm the whole program is there.
3. Rotate to landscape. Both panes visible, both scroll independently.
4. Break the code, run, and confirm the C panel shows the old code greyed out rather than empty.

---

### T-084 — Syntax highlighting

**Depends on:** T-083
**Files:** `app/src/components/CodeEditor.tsx`, `app/src/highlight.ts`

**Prompt:**
> Add syntax highlighting to the editor: keywords, strings, numbers, comments, operators in distinct colours.
>
> Write a small tokenizer in TypeScript for this — do **not** call the C compiler on every keystroke. The highlighter needs to be fast and tolerant of half-typed code; the real lexer is neither.
>
> Debounce re-highlighting by 150 ms. Re-highlighting the whole document on every keystroke is the usual cause of laggy mobile editors.
>
> Keep the keyword list in one place and generate it from `docs/keywords.md` if practical, so it cannot drift from the compiler.

**Acceptance criteria:**
- [ ] Keywords, strings, numbers, comments visually distinct
- [ ] No input lag on a 200-line file
- [ ] Half-typed strings do not break the highlighter

**Manual test:** on a low-end device.
1. Paste a 200-line program. Type at the top. Expected: no visible lag, keystrokes appear instantly.
2. Type an opening quote without closing it. Expected: highlighter does not crash or colour the rest of the file as a string permanently.
3. Compare the highlighted keywords against `docs/keywords.md`. Every keyword and alias must highlight.

Measure it: add a temporary `console.time` around the highlight call. It should be under 16 ms on a 200-line file.

---

### T-085 — File management and autosave

**Depends on:** T-084
**Files:** `app/src/screens/FilesScreen.tsx`, `app/src/storage.ts`

**Prompt:**
> Implement local file storage with AsyncStorage or react-native-fs.
>
> - Autosave the current buffer every 2 seconds after the last keystroke, and on app background.
> - Files screen: list, create, rename, delete, open. Confirm before delete.
> - On app start, reopen the last file. On very first launch, create `hello.bnl` pre-filled with a working example.
>
> Autosave matters more than it sounds. A student who loses 30 minutes of typing will not open the app again.

**Acceptance criteria:**
- [ ] Force-closing the app loses at most 2 seconds of work
- [ ] Files persist across app restarts
- [ ] Delete asks for confirmation
- [ ] First launch shows working code, not an empty editor

**Manual test:**
1. Type 20 lines. Wait 3 seconds. Force-stop the app from Android settings. Reopen. Expected: all 20 lines present.
2. Type 5 more lines and immediately force-stop (under 2 seconds). Expected: at most those 5 lines lost, the first 20 still there.
3. Create 3 files, restart, confirm all 3 listed.
4. Delete one, confirm the dialog appears, confirm it is gone after restart.
5. Clear app data, relaunch. Expected: `hello.bnl` with a runnable example, and tapping Run works immediately.

---

### T-086 — Examples and reference screen

**Depends on:** T-085
**Files:** `app/src/screens/ReferenceScreen.tsx`, `app/src/examples/*.bnl`

**Prompt:**
> Write 12 example programs ordered easy to hard: hello, variables, input, arithmetic, if, if-else, else-if chain, while loop, for loop, nested loop (pattern printing), function, recursion. Each with a one-line Bangalish description.
>
> Reference screen: a keyword table generated from `docs/keywords.md` showing BNLang keyword, C equivalent, and a two-line example for each. Plus an operator table. Plus a searchable list.
>
> Every example must compile and run correctly. Add them all to `tests/cases/` so the test suite catches it if one breaks.

**Acceptance criteria:**
- [ ] All 12 examples compile and run
- [ ] All 12 are in `tests/cases/`
- [ ] Reference table matches `docs/keywords.md`
- [ ] Opening an example does not overwrite the user's current file

**Manual test:**
```bash
./tests/run_tests.sh    # examples now included
```
Then on device: open each of the 12 examples in turn and run it. All must produce sensible output. Check that opening an example while you have unsaved work prompts before replacing it.

---

### T-087 — Stages screen (tokens and AST)

**Depends on:** T-086
**Files:** `app/src/screens/StagesScreen.tsx`

**Prompt:**
> Two sub-tabs. **Tokens**: a table of the token list with line, column, type, lexeme. **AST**: the indented tree from `result.ast` in monospace, with collapsible nodes if practical.
>
> Add a phase timing row from `result.timing_ms`.
>
> This screen exists for the Compiler Design course, not for beginners. Keep it behind the menu and do not put it in the swipe path.

**Acceptance criteria:**
- [ ] Token table matches `./build/bnlangc --tokens` output
- [ ] AST matches `--ast` output
- [ ] Timings display

**Manual test:** run the same file on desktop and device, compare outputs line by line. They come from the same C code, so any difference means the JSON serialisation is losing something.

This screen is what you demo to the examiner. Practise walking through it: source → tokens → AST → generated C, on one example.

---

## Phase 9 — Course extras

### T-090 — Usage logging for the evaluation study

**Depends on:** T-087
**Files:** `app/src/analytics.ts`, `app/src/screens/SettingsScreen.tsx`

**Prompt:**
> Log locally, per PRD section 10: every compile attempt with timestamp, source length, success/failure, error kinds and count, and time since the previous attempt. Store in AsyncStorage as a capped ring buffer of 2000 events.
>
> Add an export button that writes a CSV to the device Downloads folder or opens a share sheet.
>
> Add a visible toggle, default **off**, with a plain explanation that this is for a university study and the data never leaves the phone unless the user exports it. Do not log source code text, only its length.

**Acceptance criteria:**
- [ ] Events logged only when the toggle is on
- [ ] CSV exports with correct headers
- [ ] No source code content in the log
- [ ] Buffer caps at 2000 without unbounded growth

**Manual test:**
1. Toggle off, compile 5 times, export. Expected: empty CSV.
2. Toggle on, compile 5 times with 2 failures, export. Expected: 5 rows, 2 marked failed, error kinds present.
3. Open the CSV in a spreadsheet. Confirm columns parse and no cell contains program text.

---

### T-091 — Performance pass on a low-end device

**Depends on:** T-090
**Files:** various

**Prompt:**
> Measure against the targets in TRD section 13 on a device with 2 GB RAM. Fix anything that misses. Record the numbers in `docs/performance.md` for the report.

**Acceptance criteria:**
- [ ] Compile of 100 lines under 500 ms
- [ ] Module init under 1000 ms
- [ ] No memory growth over 50 compiles
- [ ] App startup to usable editor under 3 seconds

**Manual test:**
```bash
adb shell dumpsys meminfo <package> | grep TOTAL
```
Record memory, do 50 compiles, record again. Growth should be flat.

Time a 100-line compile using `result.timing_ms` shown in the Stages screen. Run it 10 times and take the median, not the first (first is always slower).

Write the numbers down. A performance table with real device numbers is easy evidence for the report and most projects do not have one.

---

### T-092 — Evaluation study

**Depends on:** T-091
**Files:** `docs/study/`

**Prompt:**
> Prepare the study materials from PRD section 10: pre-test (5 C-reading questions), 4 tasks of increasing difficulty, post-test (5 equivalent questions with different values), and a 5-question survey.
>
> Write `docs/study/protocol.md` describing exactly what you say to participants, how long each part takes, and what data you collect. Write `docs/study/analysis.py` to read the exported CSVs and produce the summary numbers.

**Acceptance criteria:**
- [ ] Pre and post tests are equivalent in difficulty
- [ ] Tasks are solvable with only v1 language features
- [ ] Protocol includes consent and states data stays local
- [ ] Analysis script runs on sample data

**Manual test:** run the full protocol on **two pilot participants** before the real study. You will discover that at least one task is too hard, one question is ambiguous, and the timing is wrong. Fix these, then run the real study.

Do not skip the pilot. Fixing a broken task after collecting 18 participants means collecting 18 again.

---

### T-093 — Report and presentation

**Depends on:** T-092
**Files:** `docs/report/`

**Prompt:**
> Assemble the report. Cover each point in TRD section 16, each as a named subsection with a code excerpt and a worked example.
>
> Include: the EBNF grammar, the keyword table, one full derivation showing precedence, the panic-mode synchronisation set, the semantic check list, the test suite pass counts, the device performance table, and the study results.
>
> Cite every external source properly: Hedy and any related published work, the compiler textbook used, Emscripten documentation. Verify each citation before including it.

**Acceptance criteria:**
- [ ] Every claim about related work is verified against the actual source
- [ ] All code excerpts match the current repository
- [ ] Test counts and performance numbers are real, not estimated

**Manual test:** hand the report to someone who has not seen the project. Ask them to explain, from the report alone, how an `if` statement gets from BNLang to C. If they cannot, the parser and codegen sections need work.

Then rehearse the demo: source → tokens → AST → C → run, live, on the device. Have the web version open in a browser tab as backup. Something always breaks on presentation day.

---

## Working order

Do them in ticket order, with one exception: **T-002 comes before everything else**. It is the only ticket that can invalidate the architecture, and it costs one day to run.

The other checkpoint is **T-042**. When the generated C compiles and runs correctly, the risky part is over and everything after that is refinement.
