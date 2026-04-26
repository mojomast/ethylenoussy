# Ethyleno

Ethyleno is a local C terminal/TUI produce ripening planner. It treats a kitchen inventory as a small postharvest biology system: ethylene producers, ethylene-sensitive neighbors, ripeness stage, humidity needs, chilling injury risk, mold/bruising flags, and storage zones are combined into practical storage and meal-timing recommendations.

The UI is dependency-light: ANSI terminal tables/cards, no ncurses or database required.

## Install / Build

```sh
cd ~/builds/ethyleno
make
```

This builds the `ethyleno` binary with a C11 compiler.

## Usage

Show help and CSV format:

```sh
./ethyleno --help
./ethyleno --format
```

Run the built-in 10-item demo inventory:

```sh
./ethyleno --sample
```

Analyze your own CSV file:

```sh
./ethyleno --analyze my_inventory.csv
```

Interactive paste mode:

```sh
./ethyleno --interactive
```

Paste one CSV row per produce item, then enter a blank line to analyze. If no rows are entered, interactive mode displays the sample report.

## Input CSV Format

Header is optional. Required first 6 columns:

```csv
name,category,quantity,stage,days_held,zone
```

Full documented format:

```csv
name,category,quantity,stage,days_held,zone,ethylene_production,ethylene_sensitivity,temp_pref,humidity_pref,bruised,mold,chilling_sensitive,use_window
```

- `ethylene_production` and `ethylene_sensitivity`: integers 0-5. Leave blank or omit to use built-in produce defaults.
- `stage`: `unripe`, `firm`, `near-peak`, `peak`, `overripe`, `wilted`, `bruised/cut`, `mold observed`, or `unknown`.
- `zone`: `counter`, `sunny counter`, `dark pantry`, `refrigerator shelf`, `crisper high humidity`, `crisper low humidity`, `sealed bag`, `vented bag`, or `bowl with other fruit`.
- `bruised`, `mold`, `chilling_sensitive`: `yes/no`, `true/false`, or `1/0`.

Example:

```csv
name,category,quantity,stage,days_held,zone,ethylene_production,ethylene_sensitivity,temp_pref,humidity_pref,bruised,mold,chilling_sensitive,use_window
Bananas,fruit,6,near-peak,4,bowl with other fruit,5,1,counter,ambient,no,no,yes,today
Spinach,leafy greens,1,peak,3,bowl with other fruit,0,5,refrigerator,high humidity,no,no,no,today
Avocados,fruit,3,firm,2,counter,4,1,counter then refrigerate,ambient,no,no,yes,1-2 days
```

## What Ethyleno Reports

- Ethylene conflict warnings, such as high-emitting bananas/apples near sensitive greens, herbs, or cucumbers.
- Intentional ripening opportunities, such as placing firm avocados near bananas for 12-24 hours.
- Eat-now and check-safety urgency based on ripeness, mold, bruising, days held, and use window.
- Storage actions: refrigerate after peak, keep chilling-sensitive produce out of fridge, humidify leafy/herb items, ventilate berries, separate onions and potatoes.
- Biological rationale for each recommendation.

## Tests

Run the C greatest test suite:

```sh
make test
```

The suite covers CSV parsing, profile defaults, urgency scoring, conflict detection, acceleration logic, sample analysis, and storage guidance.

## Clean

```sh
make clean
```
