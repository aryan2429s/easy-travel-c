# Easy Travel in C
### Smart Bus Transit, Seat Reservation & Crowd Prediction System
**100% Pure C Implementation (C11 Standard) — Academic & Internship Project**

---

## 📌 Project Overview

**Easy Travel in C** is a production-style terminal transit management and reservation system developed entirely in the **C programming language**. The project is architecturally divided into a dedicated **C Backend** (database persistence, Bayesian crowd prediction engine, concession calculation, and route optimization) and a **C Frontend** (interactive ANSI terminal UI, 2×2 visual seat layout matrix, printable boarding passes, and role-based portal views).

It is specifically engineered to solve real-world public transportation challenges: transit overcrowding, overbooking, fare inequality, and slow manual ticket checking.

---

## 🌟 How This Project Improves Traveling

1. **Real-Time Crowd Forecasting (Bayesian C-Engine):**
   - Public transport overcrowding is a leading source of commuter discomfort and stress.
   - Easy Travel uses a Bayesian smoothing model that factors in historical occupancy, peak-hour coefficients (morning office rush: `1.35x`, evening rush: `1.38x`, off-peak: `0.90x`, late night: `0.65x`), and day-of-week trends.
   - Commuters can sort departures by **"Least Crowded First"** to choose comfortable buses before booking.

2. **Official Government Fare Concessions:**
   - Subsidized transit passes applied during checkout:
     - `SENIOR50`: 50% discount for Senior Citizens (Age 60+)
     - `MAHILA30`: 30% subsidized fares for female commuters (State Roadways)
     - `STUDENT25`: 25% educational transit pass concession
     - `DEFENCE40`: 40% armed forces & veterans concession
     - `EASYWINTER`: 15% seasonal promotional discount

3. **Interactive Visual Seat Matrix:**
   - Visual terminal seat map showing real-time occupied `[XX]` vs available `[01]` seats in a 2×2 aisle configuration.
   - Seat collision algorithm prevents double-booking.

4. **Digital Boarding Pass & QR Security Token:**
   - Generates official boarding passes with unique PNR, Seat #, Boarding Stop, Departure Time, and an ASCII barcode / verification hash token (`TOK-...`).
   - Conductors can instantly verify tickets on-board and mark them as "BOARDED".

5. **Multi-Role Portals (4 Distinct Stakeholders):**
   - **👤 Commuter Passenger:** Search buses, check crowd forecasts, book seats with concession vouchers, print boarding passes, cancel bookings with 90% refund.
   - **🚌 Bus Pilot / Driver:** View assigned departures, inspect live passenger boarding manifests, advance stop progression, report delays/road hazards.
   - **🎫 Conductor / Ticket Inspector:** Instant ticket verification by PNR or security token, mark passengers as "BOARDED", check empty seats for on-spot walk-ins.
   - **👑 Central Command Center (Admin):** Fleet management, route management, trip scheduling, revenue analytics, publish highway road safety bulletins.

6. **Live Highway Road Bulletins & Fog Advisories:**
   - Public notice board for dense fog warnings (NH-44), speed limits, and transport circulars.

---

## 🏗️ Architecture: C Backend vs C Frontend

```
Easy Travel in c/
├── backend/                        # C BACKEND ENGINE (Core Services & Logic)
│   ├── models.h                    # Core data structs, enums & limits
│   ├── storage.h / storage.c       # Flat-file database persistence & auto-seeder
│   ├── auth.h / auth.c             # User session & role-based authentication
│   ├── crowd_engine.h / .c         # Bayesian crowd prediction & comfort scoring
│   ├── concession.h / .c           # Concession vouchers & fare calculation
│   └── travel_planner.h / .c       # Route search, intermediate stops & sorting
│
├── frontend/                       # C FRONTEND ENGINE (Terminal UI & User Portals)
│   ├── ui.h / ui.c                 # ANSI color engine, borders, 2x2 seat map & tickets
│   ├── passenger_view.h / .c       # Passenger search, seat chooser, booking & refund
│   ├── driver_view.h / .c          # Driver cockpit, passenger manifest, route progression
│   ├── conductor_view.h / .c       # Digital ticket verification, boarding check, walk-ins
│   └── admin_view.h / .c           # Fleet CRUD, trip scheduler & crowd heatmap
│
├── test/                           # C AUTOMATED TEST SUITE
│   ├── test_suite.h / test_suite.c # 10 automated unit & regression tests
│
├── data/                           # Persistent Database Files
│   ├── users.txt                   # Seeded passenger & staff accounts
│   ├── buses.txt                   # Fleet vehicles & fare multipliers
│   ├── routes.txt                  # Intercity routes & intermediate stops
│   ├── trips.txt                   # Scheduled departures & historical occupancy
│   ├── bookings.txt                # Confirmed passenger reservations
│   └── notices.txt                 # Highway & weather advisories
│
├── main.c                          # Main Application Entry Point
├── build.bat                       # One-click Windows build script (GCC)
├── run.bat                         # One-click Windows launch script
├── Makefile                        # Cross-platform Makefile
├── easy_travel.exe                 # Ready-to-run compiled C executable
├── README.md                       # Complete project manual
└── INTERNSHIP_REPORT.md            # Detailed technical report for internship
```

---

## 🚀 How to Run the Project

### On Windows:
1. Open the folder **`Easy Travel in c`** on your Desktop.
2. Double-click **`run.bat`** (or **`build.bat`** to recompile from source).
3. Or open Command Prompt / PowerShell in this folder and execute:
   ```cmd
   gcc -std=c11 -Wall -Wextra -O2 -Ibackend -Ifrontend -Itest backend/*.c frontend/*.c test/*.c main.c -o easy_travel.exe -lm
   easy_travel.exe
   ```

### On Linux / macOS / WSL:
```bash
make
./easy_travel.exe
```

---

## 🔑 Pre-Configured Demo Credentials

| Role | Username | Password | Details |
| :--- | :--- | :--- | :--- |
| **👤 Passenger** | `aryan` | `User@123` | Student commuter (`STUDENT25` eligible) |
| **👤 Passenger** | `sunita` | `User@123` | Senior citizen (`SENIOR50` eligible) |
| **🚌 Driver** | `driver` | `Driver@123` | Sr Pilot Umesh Kumar |
| **🎫 Conductor** | `conductor` | `Conductor@123` | Lead Inspector Rajesh Varma |
| **👑 Admin** | `admin` | `Admin@123` | Chief Transport Controller |

*(You can also register a new passenger account via option `[5]` in the main menu).*

---

## 🧪 Automated System Test Suite (10 Tests)

Run all tests instantly from the terminal:
```cmd
easy_travel.exe --test
```
or select **Option [7]** from the main menu.

**Verified Tests:**
1. `Crowd Prediction Invariant Bounds`: Predicted occupancy strictly bounded in `[0%, 100%]`.
2. `Confirmed Booking Invariant`: Predicted occupancy never falls below actual confirmed reservations.
3. `Off-Peak Multiplier Check`: Night departures reduce expected crowd (< 1.0x).
4. `Peak-Hour Multiplier Check`: Morning office rush (07:30 - 09:45) applies 1.35x booster.
5. `Concession Code Verification`: Validates `SENIOR50`, `MAHILA30`, `STUDENT25`.
6. `Fare Calculation Math`: Accurate rounding, discount deduction, and taxes.
7. `Double-Booking Collision Prevention`: Rejects booking attempts on already occupied seats.
8. `Multi-Stop Route Search`: Case-insensitive corridor query for origin/destination.
9. `PNR & Token Verification`: Validates security token hash and passenger ticket integrity.
10. `Role-Based Access Control (RBAC)`: Enforces role permissions across all portals.
