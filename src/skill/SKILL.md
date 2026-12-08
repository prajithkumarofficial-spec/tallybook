---
name: tallybook
description: >
  Track daily expenses and query daily, weekly, and monthly expense sums using
  the TallyBook CLI. Use when the user asks to log an expense, check weekly or
  monthly spending totals, list recent expenses, or export expenses to CSV.
---

# TallyBook Expense Tracker

TallyBook stores expenses locally in `~/.local/share/tallybook/expenses.json` and
continuously mirrors summaries, category breakdowns, graphs, and daily entries
to a single human-readable `~/Documents/TallyBook/expenses.md` ledger. It exposes
both a native Qt Quick GUI (`tallybook` / `tallybook open`) and a headless CLI.

## Commands

All non-GUI subcommands support `--json` and exit `0` on success or `1` with
errors on `stderr`.

- **Add an expense** (supports arithmetic like `45/3`, manual `#tag`, and `@date`):
  ```sh
  tallybook add "14.50 coffee" --json
  tallybook add "45/3 dinner #food @yesterday" --json
  tallybook add "28.90 uber" --date 2026-12-04 --category transport --json
  ```
- **Get daily, weekly, and monthly sums**:
  ```sh
  tallybook summary --json
  tallybook summary --date 2026-12-04 --json
  ```
- **List expenses** (`day`, `week`, `month`, or `all`):
  ```sh
  tallybook list --period week --json
  tallybook list --period month --json
  ```
- **Export CSV**:
  ```sh
  tallybook export expenses.csv --period month --json
  ```
- **Launch the GUI**:
  ```sh
  tallybook open
  ```
