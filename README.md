# The Form Nobody Can Finish

**A Night at the Access Office** is a short third-person game, built in Unreal Engine 5 with C++, about why people give up on public-benefits forms. You play a repair inspector on the night shift. Five applicants are stuck on five badly designed forms, and your job is to find the barrier, fix it, test the fix, and file the case.

Every applicant and form in the game is fictional.

![Case 1: rewriting jargon into plain language](docs/images/case-01-plain-language.jpg)

## The five cases

| # | Case | Barrier the player repairs |
|---|---|---|
| 1 | What Does This Mean? | Jargon, a vague upload label, an unclear deadline |
| 2 | The Same Question Again | Repeated name and address, data the office never uses |
| 3 | Invalid. Try Again. | Generic errors, erased input, unexplained formats |
| 4 | No Mouse, No Access | Missing labels, broken tab order, invisible keyboard focus |
| 5 | Last Applicant, Last Chance | A new mix of barriers with no tutorial feedback |

Each case follows one loop: pick up the dossier, read the evidence at the workstation, choose a revision for each field, test the revised application, then carry the stamped dossier to the outbox. Wrong choices can be undone and there is no timer.

![Case 4: the keyboard audit](docs/images/case-04-keyboard-audit.jpg)

## Controls

| Input | Action |
|---|---|
| WASD | Move |
| Mouse or arrow keys | Look |
| E | Interact with a dossier, workstation, evidence or the outbox |
| Tab / Shift+Tab | Move between controls at a terminal |
| Enter or Space | Activate the focused control |
| H | Help |
| Esc | Back or pause (restart and display settings) |

The whole game can be played from the keyboard, which is the point of Case 4.

## How it is built

- **Engine:** Unreal Engine 5.8, native C++ (about 1,500 lines), no Blueprints for game logic.
- **Game state:** `UFormGameInstance` loads and validates [`Data/cases.json`](Data/cases.json) and owns the run until restart.
- **Level:** `AFormGameMode` builds the office from engine primitives when the map loads.
- **UI:** `AFormPlayerController` drives native Slate panels with full keyboard focus.
- **Content:** the five cases, their fields, options and explanations are data, not code, so a case can be changed without recompiling.

More detail: [design](docs/design.md), [architecture](docs/architecture.md), [asset inventory](docs/assets.md).

```
Source/FormNobodyCanFinish/   C++ game module
Data/cases.json               the five cases
Content/                      map and material
Config/                       engine, input and game settings
Scripts/                      build, test and package scripts (PowerShell)
```

## Build and run

Requirements: Windows 10 or 11, Unreal Engine 5.8, Visual Studio 2022 Build Tools with "Desktop development with C++" and a Windows SDK.

```powershell
.\Scripts\check_environment.ps1
```

```powershell
.\Scripts\build_windows.ps1
```

```powershell
.\Scripts\run_tests.ps1
```

```powershell
.\Scripts\package_windows.ps1
```

Or open `FormNobodyCanFinish.uproject` in the Unreal Editor and press Play.

## Tests

Three Unreal automation tests cover the game logic:

| Test | What it checks |
|---|---|
| `Form.Cases.SchemaAndCorruption` | Case data loads, and broken or missing data is rejected |
| `Form.Progression.FiveCasesAndReplay` | All five cases can be completed and the shift replayed |
| `Form.Progression.RevalidationAndRetry` | A wrong repair can be retried and re-tested |

All three passed on the last run (1 December 2026), and the Win64 package built successfully the same day.

## Design sources

- [W3C: Form Instructions](https://www.w3.org/WAI/tutorials/forms/instructions/) and [Validating Input](https://www.w3.org/WAI/tutorials/forms/validation/)
- [WCAG 2 Overview](https://www.w3.org/WAI/standards-guidelines/wcag/)
- [OECD: Modernising Access to Social Protection](https://www.oecd.org/en/publications/modernising-access-to-social-protection_af31746d-en/full-report/component-5.html)
- [Brian M. Winn: The Design, Play, and Experience Framework](https://gel.msu.edu/winn/Winn_DPE_chapter_final.pdf)

## Credits

A Fall 2026 course project by Bivek Nath Dhruv. I set the design brief and directed the project; the C++ source, case text and build scripts were written by OpenAI Codex from that brief. Meshes, font and lighting come from Unreal Engine; there are no Marketplace or third-party assets.
