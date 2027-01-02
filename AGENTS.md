# CartelMania engineering rules

## Product goal

CartelMania is a Windows remake inspired by BannerMania.
Historical screenshots and documents are behavioral references, not assets
to copy into the repository.

## Required workflow

1. Inspect the relevant code before proposing changes.
2. Produce a plan before editing more than two production files.
3. State ambiguities and assumptions explicitly.
4. Keep each task limited to one user-visible outcome.
5. Build and test before declaring the task complete.
6. Provide a manual verification checklist for graphical or printing changes.

## Compatibility guardrails

- Do not change the minimum supported Windows version, platform toolset,
  Windows SDK, runtime library, architecture matrix, or dependency versions
  without explicit approval.
- Preserve x86 and x64 unless the task explicitly changes platform support.
- Do not introduce a new GUI framework or rendering backend without approval.

## Persistence guardrails

- Persisted XML element names and English effect/shape identifiers are stable API.
- Do not rename, remove, or reinterpret serialized values without:
  - a document format version;
  - backward-compatible loading;
  - migration tests;
  - explicit approval.
- Save/load changes require round-trip fixtures.

## Rendering guardrails

- Do not modify unrelated effects or shapes.
- Graphical changes require deterministic fixtures and before/after images.
- Never accept a visual change only because the application compiles.
- Avoid replacing established GDI+ behavior with a broad refactor unless requested.

## Scope control

- No opportunistic cleanup outside the requested area.
- No formatting entire files.
- No dependency additions without approval.
- No generated binaries, IDE user settings, or copyrighted reference assets.
- Do not merge, release, tag, or modify master directly.

## Completion criteria

A task is complete only when:

- the requested behavior is implemented;
- affected configurations build;
- automated checks pass;
- relevant manual checks are documented;
- serialization compatibility is preserved;
- the final diff contains no unrelated changes.