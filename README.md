# TallyBook

A native Omarchy desktop expense tracker built with C++ and Qt Quick. Log daily expenses with instant math & natural shorthand, inspect weekly and monthly expense sums at a glance, follow your Omarchy theme, Glassy Windows mode, and language live, and drive everything from the keyboard or CLI.

![TallyBook screenshot](docs/screenshot.png)

## Features

- **Instant Quick-Entry Dock**: Start typing `14.50 coffee`, `coffee 14.50`, `45/3 dinner #food @yesterday`, or `(24 + 6) * 1.1 team lunch` with live parsed preview chips before you hit `Enter`.
- **Manual Sorting & Custom Tags**: No automatic guessing—pick any tag manually (`Food`, `Transit`, `Home`, `Shop`, `Health`, `Leisure`) or leave entries untagged, and click **+ Custom** at the end of the tag strip (or open the **Custom Tags** tab in Settings) to add, rename, recolor, or remove tags anytime.
- **Daily, Weekly & Monthly Sums**: Dedicated hero summary cards for Today/Selected Day, Weekly Expense Sum (with 7-day sparkline & week-over-week comparison), and Monthly Expense Sum (with daily pace projection or optional budget gauge).
- **Visual Pulse Rail**: Interactive 7-day velocity bar chart, clickable monthly spending heatmap calendar, and proportional category breakdown.
- **Native Omarchy Integration**: Follows `~/.local/state/omarchy/current/theme/colors.toml` (dark or light mode and semantic category colors), Omarchy Window Opacity (`Glassy Windows` translucent frosted surfaces), and Hyprland `decoration:rounding` live, switches cleanly between **English** and **German (Deutsch)** inside Settings, uses `xdg-desktop-portal` for CSV export / CSV, Markdown & JSON import, saves atomically to `~/.local/share/tallybook/expenses.json`, and continuously mirrors everything (monthly/weekly/daily totals, visual bar graphs, category breakdown, and daily entries) to a single readable `~/Documents/TallyBook/expenses.md` ledger (with automatic recovery if the JSON file is lost or corrupted).
- **Undoable & Keyboard-First**: Full undo/redo (`Ctrl+Z` / `Ctrl+Shift+Z`), inline row editing, quick-repeat chips, and a `?` shortcut overlay.

## Keyboard Shortcuts

| Shortcut | Action |
| --- | --- |
| `Space` / `N` | Focus quick-add bar |
| `/` | Filter expenses |
| `1` / `2` / `3` / `4` | Switch view: Day / Week / Month / All |
| `H` / `L` or `←` / `→` | Step to previous / next day |
| `T` | Jump to today |
| `J` / `K` or `↓` / `↑` | Select expense row |
| `E` / `Enter` | Edit selected expense inline |
| `Delete` / `Backspace` | Delete selected expense |
| `Ctrl+Z` / `Ctrl+Shift+Z` | Undo / Redo |
| `Ctrl+E` / `Ctrl+O` | Export CSV / Import CSV or JSON |
| `Ctrl+,` / `Ctrl+B` | Settings (language, currency, budget, week start) |
| `?` | Toggle keyboard shortcuts overlay |
| `Q` / `Ctrl+Q` | Quit |
| `Esc` | Cancel edit, clear filter, or drop input focus |

## CLI Usage

TallyBook also works headlessly (`QT_QPA_PLATFORM=offscreen`) for terminal workflows and agents:

```sh
tallybook open
tallybook add "14.50 coffee" --json
tallybook add "45/3 dinner #food @yesterday" --json
tallybook summary --json
tallybook list --period week --json
tallybook export expenses.csv --period month --json
tallybook skill install
```

## Build, Test & Install (Arch / Omarchy)

```sh
./bin/build
./bin/test
./bin/install   # builds Arch package and installs via makepkg -fsi
```
