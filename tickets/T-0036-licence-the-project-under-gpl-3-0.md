---
id: T-0036
title: Licence the project under GPL-3.0
type: docs
state: review
tier: small
created: 2026-12-28
updated: 2026-12-28
depends: []
context: [README.md, CONTRIBUTING.md]
commits: []
---

## Goal

The repository has no licence of its own, so nobody may legally use the code or contribute to it. The maintainer decided on 28 December 2026: GPL-3.0. Add the licence text and say in README and CONTRIBUTING what it means for users and contributors.

## Context

README has a section on the licences of bundled files (fonts, LVGL); nothing states the project's own licence. Linked or bundled parts are compatible with GPL version 3: LVGL and cJSON (MIT), libcurl (curl licence), libdrm (MIT), Material Design Icons (Apache 2.0), DejaVu fonts (Bitstream Vera licence). The planner builds this at the maintainer's request, the maintainer reviews it. One point is the maintainer's to confirm: the wording chosen is "version 3 or, at your option, any later version", the form the licence's own appendix recommends; "version 3 only" would be the alternative.

## Scope

`LICENSE` with the unchanged text from gnu.org; a licence section in README; a sentence in CONTRIBUTING that contributions are accepted under the same licence. No headers in the source files and no change to the app.

## Acceptance criteria

- [x] `LICENSE` holds the GPL version 3 text, and README and CONTRIBUTING name the licence

## Verification

`LICENSE` is byte-identical to https://www.gnu.org/licenses/gpl-3.0.txt as fetched on 28 December 2026 (sha256 3972dc97...b36986, 674 lines). `python3 tools/tickets.py check` passes. Not verified: no lawyer has looked at the compatibility list in the Context; it follows the FSF's published compatibility notes as the planner knows them.

## Log

- 2026-12-28 planner-fable: draft -> ready
- 2026-12-28 planner-fable: ready -> in_progress. Built by the planner at the maintainer's request
- 2026-12-28 planner-fable: in_progress -> review. Waits for the maintainer: licence text, wording 'or later', compatibility list

## Result

