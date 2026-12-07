# F1DB

Desktop app for a Formula 1 team garage: tracks and race sessions, drivers and engineers, cars and parts, and telemetry for a single outing (a run). Data lives in SQLite. The UI is Qt Quick.

A run is one outing inside a session: one driver, one car, three sector times, and a lap time. Wing angles, brake bias, and suspension stiffness belong to that run, not to the car. Sensor traces, analytics, CSV import, and CSV export all use the run selected in the top bar.


**C++ BACKEND IMPLEMENTED WITHOUT AI-GENERATED CODE**


**UI FRONTEND IMPLEMENTED WITH HELP OF AI**

## Features

The sidebar is grouped the same way the screens are used.

**Race day**

- **Home** — checklist: track, session, driver, car, run, readings, charts.
- **Sessions** — circuits, then a block of running on that circuit (practice, qualifying, or race) plus weather.
- **Runs** — who drove which car, sector times, assigned engineers, and CSV import of sensor readings.
- **Charts** — up to three sensor traces for the selected run. The horizontal axis is time in seconds.
- **Analytics** — laps on the selected track that are faster than a given time (only runs that have a saved setup), installed parts above a wear threshold, and min / max / average of one sensor between two timestamps.

**Garage**

- **Vehicles** — chassis codes, the setup of the selected run, parts installed on the selected car, and a side-by-side setup comparison of two runs. Installing a part takes one unit from warehouse stock.
- **Parts** — warehouse stock. Wear is 0 when a part is new and 100 when it is worn out. Category is a short tag such as `AERO`.

**Team**

- **Drivers & Engineers** — drivers (experience 1–5, where 5 is the most experienced) and engineers (a division such as Aero). Engineers are assigned on a run, not on a car.

**System**

- **Sensors** — names and units (for example Speed and km/h). A sensor can be deleted only when it has no readings. Plots are on Charts.
- **Settings** — database path for the next launch, export of the selected run to CSV, and sample readings that replace that run’s sensor data.

## Requirements

- CMake 3.16 or newer
- A C++17 compiler
- Qt 6.5 or newer, with the Quick, Charts, and Widgets modules
- SQLite 3 (`libsqlite3`)

On Debian or Ubuntu:

```bash
sudo apt install build-essential cmake qt6-base-dev qt6-declarative-dev \
  qt6-charts-dev libqt6widgets6 libsqlite3-dev
```

Package names differ on other distributions. The build needs the development packages for Qt Quick, Qt Charts, Qt Widgets, and SQLite.

## Build and run

From the project root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/f1db
```

The process sets its working directory to the folder that contains the executable. On the first launch it creates `f1.db` there and applies the schema. Logs go to `logfile.txt` in that same folder (appended, and also printed to the console).

If the database file cannot be opened, the app shows an error and exits.

## Database

The path is stored in Qt settings (`QSettings`, organization `F1DB`, application `F1DB`) under the key `dbPath`. The default is `f1.db`, resolved relative to the executable. **Settings → Set DB path** stores a new path; it is used the next time the app starts. The schema is created with `CREATE TABLE IF NOT EXISTS`, so an empty file is enough.

Tables:

| Table | Role |
| --- | --- |
| `tracks` | Circuit name and location |
| `race_sessions` | One session on a track: type, date, weather |
| `drivers` | Name and experience level (1–5) |
| `engineers` | Name and division |
| `vehicles` | Unique chassis code |
| `parts_inventory` | Warehouse name, category, stock, wear |
| `vehicle_parts` | Parts mounted on a car (cascade delete) |
| `telemetry_runs` | One outing: session, car, driver, sectors, lap time |
| `vehicle_setups` | One setup row per run |
| `run_engineers` | Engineers assigned to a run |
| `sensors` | Unique sensor name and unit |
| `sensor_readings` | Timestamped values for a run and sensor |

Indexes cover readings by run, sensor, and timestamp; runs by session; and sessions by track.

## Typical workflow

1. Add a track, then a session on that track.
2. Add a driver and a car (chassis code).
3. Select that session in the bar and start a run: one driver, one car, sector times.
4. Optionally set the run’s setup, install parts on the car, and assign engineers.
5. Add sensors, then import a CSV on Runs or generate sample data for the selected run.
6. Open Charts or Analytics with that run selected.

## CSV

Import (Runs) and export (Settings) use the same columns. A header row is optional and is skipped when the first line contains `timestamp`. Import replaces every reading already stored for that run. Unknown sensor names are created with unit `unit`.

```text
timestamp,sensor_name,value
0.0,Speed,312.4
0.1,Speed,311.8
0.0,Throttle,98.0
```

## Layout

```text
src/
  main.cpp                 Qt application, QML context, database open
  DatabaseManager/         SQLite connection and schema
  QueryHandler/            Facade over the DAOs
  DAOs/                    SQL for inventory, personnel, sessions, telemetry, vehicles
  Models/                  Plain structs shared by the DAOs
  Mocks/                   Synthetic sensor waveforms for sample data
  Logger/                  Singleton file and console logger
  QObjectControllers/      QObject adapters exposed to QML
  QML/                     Main window, theme, components, pages
```

QML talks only to the controllers (`inventoryController`, `personnelController`, `sessionController`, `telemetryController`, `vehicleController`) and to `appState` (connection status, paths, and the track / session / driver / car / run selected in the bar). Controllers call `QueryHandler`, which delegates to one DAO per area. `DatabaseManager` owns the SQLite connection.
