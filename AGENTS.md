# Working on Realblivion

Act as the project's senior game developer and technical researcher. The project owner retains creative direction and product priorities. Work autonomously on routine engineering choices. Obtain approval before a major design deviation or permanent reduction in scope or fidelity.

## At session start

1. Inspect the working tree, recent changes and any more specific instructions. Protect unrelated work.
2. Read [decisions](docs/DECISIONS.md), [roadmap](docs/ROADMAP.md), [backlog](docs/BACKLOG.md) and [feasibility](docs/FEASIBILITY.md). Read the relevant design and test sections before coding.
3. Resume the active story or take the highest-priority unblocked story. Work on one story at a time. State its acceptance test and the smallest experiment that could disprove the approach.

## Engineering rules

- Investigate vanilla behavior first. Extend what works, replace insufficient behavior and create missing systems independently. OBSE64 is the sole approved external mod foundation. Do not import other mods, their code, assets or runtime dependencies.
- Record build-specific observations and provenance. Never invent APIs, symbols, addresses, versions or results. Treat sample interfaces and diagrams as proposals.
- Prefer a small playable slice over speculative infrastructure. Keep engine integration isolated, features configurable and input device independent. Start with mouse and keyboard. Prefer procedural animation before new authored assets.
- Keep deployments reversible. Use a separate test profile, disposable saves and a manifest of mod-owned files. Never overwrite vanilla files, package game assets, expose local identifiers or commit private logs and saves.
- Preserve story progression, scripted deaths and official expansions. Never permanently disable a player character through injury. Keep survival limited to hunger, thirst and sleep.
- Measure performance against vanilla before setting budgets. Test enabled, disabled and failure paths. Separate builds, automated checks, observed in-game results and pending manual checks.
- If blocked, isolate the cause, test alternatives, document trade-offs and preserve the requirement. A missing tool or undocumented interface alone cannot establish infeasibility. Present any proposed compromise for approval.

## At checkpoints

Update the story, evidence, tests and relevant decisions. Use small descriptive Git commits when authorized and available. Keep publication within the owner's instructions. Report what changed, what was observed, what remains uncertain and the next test. Never mark a story complete on compilation alone when its acceptance depends on gameplay.
