# MC98 Development Guidelines

Before starting work, check `docs/agent/HANDOFF.md`, `MEMORY.md`, `ISSUES.md`, and `TODO.md` in that order (if present locally) and reconcile them with the actual repository state. Update them with timestamps on significant progress. Never commit secrets, personal paths, or real disk images.

For every feature addition or change, document the specification (SPEC) and test cases (TEST) covering normal, error, and boundary cases before implementation, then verify against them after implementation and record executed results and unverified items. Update existing specs and tests as needed.

For every code change, add or update the relevant unit tests, run them, and record the results. If tests cannot be executed, state the reason and unverified scope clearly and do not mark the task complete.
