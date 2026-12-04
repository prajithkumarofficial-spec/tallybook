---
name: tally
description: >
  Track daily expenses and query daily, weekly, and monthly expense sums using
  the Tally CLI. Use when the user asks to log an expense, check weekly or
  monthly spending totals, list recent expenses, or export expenses to CSV.
---

# Tally Expense Tracker

Tally stores expenses locally in `~/.local/share/tally/expenses.json` and
continuously mirrors summaries, category breakdowns, graphs, and daily entries
to a single human-readable `~/Documents/Tally/expenses.md` ledger. It exposes
both a native Qt Quick GUI (`tally` / `tally open`) and a headless CLI.

## Commands

All non-GUI subcommands support `--json` and exit `0` on success or `1` with
errors on `stderr`.

- **Add an expense** (supports arithmetic like `45/3`, manual `#tag`, and `@date`):
  ```sh
  tally add "14.50 coffee" --json
  tally add "45/3 dinner #food @yesterday" --json
  tally add "28.90 uber" --date 2026-12-04 --category transport --json
  ```
- **Get daily, weekly, and monthly sums**:
  ```sh
  tally summary --json
  tally summary --date 2026-12-04 --json
  ```
- **List expenses** (`day`, `week`, `month`, or `all`):
  ```sh
  tally list --period week --json
  tally list --period month --json
  ```
- **Export CSV**:
  ```sh
  tally export expenses.csv --period month --json
  ```
- **Launch the GUI**:
  ```sh
  tally open
  ```
