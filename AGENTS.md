# Coding rules

## Comments
Write no comments. Make the code explain itself with names, types and smaller functions.
Allowed: license headers, doc comments on exported API (one or two lines), and behavior forced by an external dependency or platform that code cannot express.

## Working documents
Plans, specs, tickets, research notes and reports go in `.scratch/`. It is never committed, even when a skill says to save or commit the file elsewhere.
Commit documentation only when I ask for it. `GLOSSARY.md` and `docs/adr/` are the exceptions.

## Writing for people
Docs, commit messages, PR text and replies are for a human who has not seen this session.
Lead with what changed or what I need to decide. Use whole sentences and plain words. Define a term the first time you use it.

## Functions
One function does one job. The linters set the limits; split by responsibility, not into one-caller wrappers.
Keep functions small enough for one screen and free of deep nesting.
Never raise a limit or add a suppression without asking me.

## Memory and errors
Every allocation has one owner, and ownership transfers at explicit call boundaries.
Always check allocation and I/O results at the boundary where they can fail.
Free resources on every exit path, including error paths.
Never ignore a compiler warning; fix the code or ask me about the warning.

## Refactoring
No backward compatibility. Migrate every caller and delete the old API, type, field and flag in the same change.
No aliases, shims, fallbacks, deprecated wrappers or `v2` names.
If something outside this repository depends on it (stored data, a published API, a client already installed), stop and ask.

## Design
- Settle the data types before writing logic.
- For a new requirement, design as if it had existed from the start. Do not bolt it on.
- Delete before adding. Choose the smallest change that leaves a clean design.
- Validate input at the boundaries and trust it inside.
- Representation and lifetime follow from the data model; do not add casts or pointer tricks to dodge it.
- Fix the root cause. Reproduce a bug before fixing it.

## Before saying you are done
Run these and fix what your change introduced:
- Build with warnings as errors: the project's build command with `-Wall -Wextra -Werror`
- Tests: the project's test command, run under `-fsanitize=address,undefined` when the build system supports it
- Lint: `clang-format --dry-run --Werror` on changed files and `clang-tidy` with the project's configuration
- Read your diff and remove comments, compatibility code and stray documents.
Report what you ran and the result.
