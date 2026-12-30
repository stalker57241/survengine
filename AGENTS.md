# AI Agent Instructions for `survengine`

STOP. Read these rules carefully before modifying code or preparing a Pull Request.

1. **TARGET BRANCH RESTRICTION:** Never target the `root` branch for AI-assisted or AI-generated changes. All Pull Requests containing code generated, refactored, or substantially written by AI agents MUST target the `experimental-AI` branch.
2. **NO DIRECT MERGES TO `root`:** Only human-authored code (where AI was used at most as a linter/spellchecker for minor typos) is allowed in `root`.
3. **MANDATORY DISCLOSURE:** If you assist in writing code, tests, or documentation, explicitly state your role in the commit message and PR description (e.g., `Assisted by <Agent Name>`).
4. **ATOMIC COMMITS & CODE STYLE:** Never lump multiple changes into a single giant commit. Break down each substantial change (e.g., build configuration, core API updates, example code, documentation) into separate, self-contained, atomic commits that each compile cleanly. Follow existing C11 idioms, use internal engine helpers (such as `survLog` and `survPathAbsolute` instead of raw SDL equivalents where applicable), and ensure clean compilation with `-Wall -Wextra`.
