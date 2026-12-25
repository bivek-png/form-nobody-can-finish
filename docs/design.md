# Design, Play, and Experience

Initial design, December 1, 2026. The player is a repair inspector on the night shift at a fictional access office. The learning goal is to recognize and repair form barriers that can delay or prevent access to public assistance. Administrative complexity and unclear information contribute to non-take-up. [OECD, Modernising Access to Social Protection](https://www.oecd.org/en/publications/modernising-access-to-social-protection_af31746d-en/full-report/component-5.html)

| Case | Designed barrier | Play | Intended experience and evidence |
|---|---|---|---|
| What Does This Mean? | Jargon, upload label, unclear deadline | Review applicant note and sample guidance. Repair fields. | Identify and clarify expectations. |
| The Same Question Again | Repeated address and name, unnecessary job data | Read the business rules and decide what to reuse or remove. | Recognize the time and privacy costs of redundant input. |
| Invalid. Try Again. | Generic errors, erased input, unclear formats | Match messages to fields and revise recovery rules. | See why a retry should preserve progress. |
| No Mouse, No Access | Missing labels, broken tab order, invisible focus, mouse-only control | Diagnose, fix, and traverse a keyboard test form. | Experience the difference between a reachable and unreachable control. |
| Last Applicant, Last Chance | A novel mix of barriers | Repair without tutorial feedback ahead of the test and file the outcome. | Apply prior lessons to a new situation. |

Evidence, repair, simulated outcome and physical filing form one loop. Movement requires visiting a dossier and a desk, and then carrying success to the outbox. The story treats frustration as an effect of the form design. Repair choices are reversible and time has no effect on scores. A successful transfer case provides in-game evidence about the choices made. Human pacing, comprehension, and usability require observation in a playtest.

The technology plan uses native Unreal C++ for progression, engine primitives for the room, JSON for fictional cases, gamepad-independent keyboard navigation, and a single cooked map. The level keeps the physical work surface visible behind the repair interface. [Brian M. Winn, The Design, Play, and Experience Framework](https://gel.msu.edu/winn/Winn_DPE_chapter_final.pdf)

Form instructions belong close to the associated fields. Validation should identify the field and explain the remedy. Keyboard users need a predictable focus sequence and visible focus. [W3C Form Instructions](https://www.w3.org/WAI/tutorials/forms/instructions/), [W3C Validating Input](https://www.w3.org/WAI/tutorials/forms/validation/), [WCAG 2 Overview](https://www.w3.org/WAI/standards-guidelines/wcag/)
