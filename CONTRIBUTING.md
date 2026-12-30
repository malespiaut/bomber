# Contributing

The game is being ported to SDL3 and ENet. The
[milestones](https://github.com/malespiaut/bomber/milestones) are done in
order. Build and test commands are in the [README](README.md).

## From issue to merge

1. **Issue.** It says what a player sees, as Given / When / Then.
2. **Acceptance tests.** [Scripts](tests/acceptance/README.md), written first,
   by someone other than the implementer. They are marked as not delivered, so
   the test run stays green.
3. **Code.** Unit tests come first for new logic. For a bug, a test must fail
   before the fix and pass after it. The commit that delivers a function
   removes the mark from its acceptance tests.
4. **Pull request.** One per issue, with `Closes #12`. Branch: `12-short-name`.
5. **Review.** By someone other than the author, posted as a comment. The
   reviewer checks every criterion, and that the tests fail without the change.
6. **Merge.** Only when all checks pass, no reported defect is open and the
   branch is up to date with `master`:
   `tools/merge-pr.sh 12`, which refuses otherwise. Never squash or rebase.

## Commits

- One logical change each. Every commit builds and passes all tests, so that
  `git bisect` works.
- Subject: imperative, 50 characters at most, no full stop. The body says what
  and why, in lines of 72 characters.

## Tests

- Never weaken or delete a test or reference file to make the checks pass. If
  one is wrong, correct it in its own commit and say why.
- Delete `build/tests/*.tmp` when switching between old commits: a leftover
  settings file makes tests fail.

## Code

- Each layer uses only the one below it: `app`, `ui`, `platform`, `net`,
  `core`. `src/core/` contains no Windows or SDL code, and only `src/platform/`
  includes SDL.
- Check everything that comes from the network or from a file.
- Early returns, named constants, braces on every `if` in new code. Leave
  unrelated code alone.

## When stuck

After two failed attempts, add the `blocked` label, write down what was tried
in the issue, and stop.
