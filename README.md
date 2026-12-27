# Realblivion

A first-person combat and immersion overhaul in development for **The Elder Scrolls IV: Oblivion Remastered**.

**Phase 0 · Sword encounter test.** The [first recorded encounter](docs/RESEARCH.md#r10--rb-003--player-operated-first-person-sword-encounter) showed eight reticle flashes followed by visible reductions in a Goblin’s health bar. The [local viewer](docs/PHASE0.md#4-compare-two-swings) separates these observations from mouse presses. Damage timing and live blade and ankle positions remain open.

The first gameplay experiment is a sword strike to a bandit's ankle. Can we distinguish a hit from a near miss, get the right leg to buckle, and see the injury change how the bandit fights after getting back up?

That small encounter tests the connection between weapon motion, anatomy, movement, animation and AI. It comes before a full duel or a new survival system.

## Start here

| If you want to… | Read |
|---|---|
| Understand the player experience | [Vision](docs/VISION.md) and [game design](docs/GDD.md) |
| See what's settled and what's open | [Decision record](docs/DECISIONS.md) |
| Start a development session | [Agent instructions](AGENTS.md) and [initialization prompt](INITIALIZATION.md) |
| Choose the next task | [Roadmap](docs/ROADMAP.md) and [backlog](docs/BACKLOG.md) |
| Investigate the engine | [Research plan](docs/RESEARCH.md) and [feasibility matrix](docs/FEASIBILITY.md) |
| Reproduce Phase 0 | [Launch checks](docs/PHASE0.md) and [diagnostic build](plugin/README.md) |
| Evaluate an implementation | [Proposed architecture](docs/ARCHITECTURE.md) and [test plan](docs/TESTING.md) |
| See delivered changes | [Changelog](CHANGELOG.md) |

## Scope

Build from scratch using vanilla systems and Oblivion Remastered Script Extender (OBSE64). No other mods are required or bundled by design. The current diagnostic targets Steam 1.512.105.0 and OBSE64 0.2.2. Keep the base game, official expansions and original files intact.

See the [active story](docs/BACKLOG.md) before starting work. The startup probe and optional metadata survey run separately. The recorder needs neither DLL. Only the player starts a capture. Keep images, logs and saves private. No combat or save changes are implemented.
