# Easy Travel in C: Internship Technical Report
### Engineering a Modular Public Transit Reservation & Crowd Forecasting System in C11

---

## 1. Abstract & Introduction

Public transportation in high-density commuter corridors frequently suffers from overcrowding, uneven vehicle passenger distribution, and rigid ticketing procedures. 

**Easy Travel in C** is designed and implemented as a 100% C-language solution adhering strictly to the **C11 standard**. It demonstrates how systems programming in C can deliver a lightweight, high-performance, and feature-complete transit management application with zero external runtime dependencies.

The system features:
- A **C Backend** handling data structures, file persistence, authentication, Bayesian crowd prediction, and routing.
- A **C Frontend** offering rich ANSI terminal rendering, an interactive 2×2 visual seat layout matrix, printable digital boarding passes, and role-based workflows for Passengers, Drivers, Conductors, and Administrators.

---

## 2. Mathematical Formulation of the Crowd Prediction Engine

Public transit demand is influenced by historical baseline patterns, time of departure, day of the week, and real-time confirmed reservations. The crowd prediction engine computes predicted occupancy percentage $P$ in three distinct stages:

### Stage 1: Bayesian Smoothing of Historical Baseline
When a transit route or departure time slot has few recorded samples $n$, raw historical averages can lead to extreme variance. We apply Bayesian prior smoothing toward an uninformative prior $\mu_0 = 50.0\%$ with pseudo-count prior weight $k = 10$:

$$\mu_{\text{smoothed}} = \frac{n \cdot \mu_{\text{historical}} + k \cdot \mu_0}{n + k}$$

### Stage 2: Time-of-Day & Day-of-Week Multipliers
Commuter density varies sharply across the day:
- **Morning Peak (07:30 - 09:45):** Multiplier $M_{\text{time}} = 1.35$ (Office/college commuter rush)
- **Early Morning (06:00 - 07:30):** Multiplier $M_{\text{time}} = 1.15$
- **Evening Return Peak (16:30 - 19:45):** Multiplier $M_{\text{time}} = 1.38$
- **Off-Peak Mid-day (10:00 - 16:00):** Multiplier $M_{\text{time}} = 0.90$
- **Late Night (after 21:00 or before 06:00):** Multiplier $M_{\text{time}} = 0.65$
- **Day of Week $M_{\text{day}}$:** Monday & Friday (+8%), Sunday (-20%).

The expected historical demand $D_{\text{expected}}$ is computed as:
$$D_{\text{expected}} = \min(100.0, \max(5.0, \mu_{\text{smoothed}} \cdot M_{\text{time}} \cdot M_{\text{day}}))$$

### Stage 3: Real-Time Blending & Invariant Preservation
Let $O_{\text{current}} = \frac{\text{booked\_seats}}{\text{total\_seats}} \times 100.0\%$.

The blended raw prediction is:
$$P_{\text{raw}} = 0.50 \cdot D_{\text{expected}} + 0.50 \cdot O_{\text{current}}$$

**Critical Mathematical Invariant:**
A bus's predicted occupancy cannot be less than the seats already booked and confirmed:
$$P = \max(P_{\text{raw}}, O_{\text{current}})$$

During peak periods ($M_{\text{time}} \ge 1.25$), a walk-in absorption factor is added:
$$P_{\text{final}} = \min(100.0, P + (100.0 - P) \cdot 0.20)$$

---

## 3. C Architecture & Design Patterns

1. **Separation of Concerns (Backend vs Frontend in C):**
   - `backend/`: Business rules, entities (`models.h`), flat-file I/O (`storage.c`), user sessions (`auth.c`), crowd forecasting (`crowd_engine.c`), concession validation (`concession.c`), and route planning (`travel_planner.c`).
   - `frontend/`: UI styling, ANSI screen manipulation, seat matrix visualizer (`ui.c`), and dedicated stakeholder view menus (`passenger_view.c`, `driver_view.c`, `conductor_view.c`, `admin_view.c`).

2. **Data Persistence Engine:**
   - Human-readable pipe-delimited flat-file database stored in `data/`.
   - Automatic seeding on first run ensures immediate out-of-the-box readiness.
   - Automatic data persistence upon exit guarantees zero loss of user reservations.

3. **Memory Safety & Defensive Programming:**
   - Bounded string routines (`strncpy`, `snprintf`) with explicit null termination.
   - Array bounds checks on all entities (`MAX_USERS`, `MAX_BUSES`, `MAX_TRIPS`, `MAX_BOOKINGS`).
   - Pure ANSI C11 standard with zero external third-party library dependencies.

---

## 4. Test Suite & Verification Results

The embedded test harness (`test/test_suite.c`) executes 10 automated unit and integration tests:
1. Mathematical occupancy bounds verification within $[0\%, 100\%]$
2. Invariant preservation ($P \ge O_{\text{current}}$)
3. Off-peak demand reduction verification
4. Morning peak rush multiplier validation
5. Government concession code validation
6. Fare calculation, discount rounding, and net total checks
7. Double-booking seat conflict rejection
8. Route search across origin, destination, and intermediate stops
9. PNR and security token lookup verification
10. Role-based access control (RBAC) authentication

**Outcome:** 10 / 10 Tests Passed (100% Success Rate).
