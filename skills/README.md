# skills/

This directory is the project's living documentation and knowledge base. It is
where design plans, research findings, changelogs, and decision records are kept
so that the reasoning behind the codebase is recoverable, not just the code
itself.

It is deliberately separate from `docs/`, which is reserved for reference
documentation about the shipped code (mathematical formulation, module
boundaries, API notes). `skills/` is the working memory: how we got here, what
was investigated, what was decided, and why.

## Layout

```
skills/
    README.md                     This file.
    CHANGELOG.md                  Chronological log of notable changes to the project.
    plans/
        00-original-plan.md       The original project plan (preserved verbatim).
        01-revamped-plan.md       The current, research-backed plan of record.
    research/
        *.md                      Research reports that informed the plans.
    decisions/
        *.md                      Architecture Decision Records (ADRs), added as decisions are made.
```

## Conventions

- Every document is dated and self-contained.
- Research reports cite sources with URLs so claims can be re-verified.
- The plan of record is `plans/01-revamped-plan.md`. Older plans are kept, not
  deleted, so the evolution of the design is legible.
- Changelog entries are added whenever something notable ships, in reverse
  chronological order.
- Same hygiene standards as the rest of the repository: no emojis, no decorative
  Unicode, plain prose, claims backed by evidence.
