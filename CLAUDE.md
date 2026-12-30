# Repository rules for Claude

- Always work on `main`. Do not create a feature branch (`git checkout -b`, `git switch -c`, worktrees) unless the user explicitly asks for one in that message.
- Commit only on milestones (a function or class rebuilt, built, checked and documented), not after each step.
- Push milestone commits to `origin/main`. Never force-push.
- Do not commit secrets or the user's game saves in `Save\`; only the test saves in `tools\test\savegames\`.
- Build rules are in `.claude/skills/s4-rebuild/SKILL.md`, test rules in `.claude/skills/s4-test/SKILL.md`, C++ coding rules in `.claude/skills/s4-coding/SKILL.md`.
- One type per header: each top-level class, struct, union or enum goes in its own header; a new header is named after its type (`CellKind.hpp`). Types nested inside a class stay there, and the typedefs, constants, inline helpers and `static_assert`s of a type live with it. Some headers outside `src/game` still hold several types; do not add types to them.
- Do not abbreviate in names (types, files, members, functions, variables) where a full word is possible: `CellRectangle`, not `CellRect`. Names that come from the game (RTTI classes such as `CEvn_Event`), from a library or an API, and loop indices or coordinates such as `i`, `x`, `y` stay. Existing names are renamed only when asked or when the code is being changed anyway.
- Use absolute paths in shell commands, above all when copying, moving or deleting files (quoted: the game folder has spaces). Do not `cd` and then use relative paths: that raises a permission question. Say the same to agents.
