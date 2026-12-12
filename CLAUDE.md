# Repository rules for Claude

- Always work on `main`. Do not create a feature branch (`git checkout -b`, `git switch -c`, worktrees) unless the user explicitly asks for one in that message.
- Commit only on milestones (a function or class rebuilt, built, checked and documented), not after each step.
- Push milestone commits to `origin/main`. Never force-push.
- Do not commit secrets or the user's game saves in `Save\`; only the test saves in `tools\test\savegames\`.
- Build and test rules are in `.claude/skills/s4-rebuild/SKILL.md`.
