# Agent Memory — LightSuite

Floating memory: newest entries first. Format: `date | user intent | summary of work done | commit`.
Keep at most 30 entries; archive older entries under `docs/agents/history/`.

- 2026-12-28 | Settings layout cleanup + v0.3.0 updates/readiness | Reworked Settings geometry: shared constants for paint/hots, preferences grouped card (64px rows, dividers), 456/16/356 columns, 38px app-start rows, 164px updates card, 136px readiness card, 56px link rows with 12px gaps; kept centralized tokens/fonts; added self-update/readiness/setup hardening from subagent; `Needs-Resource` uses `-ge` so rebuilt app payload never leaves a stale setup; `release-local` setup sha `77bdce41...2d33`, installed v0.3.0 hash match PID 22636 | pending
- 2026-12-28 | Docs/harness sweep | Consolidated plan into pending, removed legacy handoff/archive docs, updated qa-coverage refs; baseline green: TEST_OK 283, LIGHTLINK_TEST_OK 24, render failures=0, FLOWS_DONE failed_variants=0 | pending
- 2026-12-27 | Create repo-specific agent rules after global rules reset | Added `AGENTS.md` and `docs/agents/memory.md`; legacy handoff docs removed later | pending
