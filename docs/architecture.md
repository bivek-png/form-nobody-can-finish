# Architecture

`UFormGameInstance` loads and validates `Data/cases.json`, then owns the `FFormRun` state until an explicit restart. The JSON file is listed as a runtime UFS dependency by the module rules. Options are selected by index from the UI and validated against stable option IDs. Each progress record keeps evidence, selections, incorrect attempts, simulation count, audit completion, and timing.

`AFormGameMode` constructs the office and player start when the editor-authored map loads. The room uses collision-enabled floor, walls, and desk surfaces, primitive meshes, a shared editor-authored color material, and limited shadow-free local lighting. A character uses capsule collision, perspective camera and spring arm. Active physical targets expose proximity prompts and are guarded by both range and run stage.

`AFormPlayerController` controls camera and input mode. The native Slate panels use keyboard focus and fit their content to the viewport. The workstation state shows one repair field at a time, while the physical monitor stays in view. Case 4 demonstrates the broken sequence by skipping a control and accepts verification by keyboard activation of the repaired sequence. Case 5 defers correctness explanations until the application test.

The desk props are generated when the game mode starts. The saved map is a valid editor asset for that entry point, and its procedural office appears during play. The engine requires the project C++ binaries to load its native classes.
