#include "test_suite.h"
#include "../backend/crowd_engine.h"
#include "../backend/concession.h"
#include "../backend/storage.h"
#include "../backend/travel_planner.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

int test_suite_run_all(Database* db) {
    int total = 10;
    int passed = 0;

    printf("\n  ========================================================================\n");
    printf("        RUNNING EASY TRAVEL AUTOMATED SYSTEM TEST SUITE (10 TESTS)        \n");
    printf("  ========================================================================\n");

    /* Test 1: Crowd Prediction Bounds Check */
    Trip t_test;
    memset(&t_test, 0, sizeof(Trip));
    t_test.id = 999;
    t_test.bus_id = 1;
    strcpy(t_test.departure_date, "2026-11-26");
    strcpy(t_test.departure_time, "08:30");
    t_test.historical_avg_pct = 60.0;
    t_test.sample_count = 25;

    CrowdPrediction p1 = crowd_predict_trip(db, &t_test);
    if (p1.predicted_occupancy_pct >= 0.0 && p1.predicted_occupancy_pct <= 100.0 &&
        p1.confidence_score >= 0.70 && p1.confidence_score <= 1.0) {
        printf("  [PASS] Test 01: Crowd prediction mathematically bounded within [0%%, 100%%]\n");
        passed++;
    } else {
        printf("  [FAIL] Test 01: Crowd prediction out of bounds: %.1f%%\n", p1.predicted_occupancy_pct);
    }

    /* Test 2: Invariant: Predicted Occupancy >= Confirmed Bookings */
    Trip t_busy;
    memset(&t_busy, 0, sizeof(Trip));
    t_busy.id = 2;
    t_busy.bus_id = 4;
    strcpy(t_busy.departure_date, "2026-11-26");
    strcpy(t_busy.departure_time, "08:30");
    t_busy.historical_avg_pct = 20.0;
    t_busy.sample_count = 5;

    CrowdPrediction p2 = crowd_predict_trip(db, &t_busy);
    double booked_pct = ((double)p2.current_booked_seats / (double)p2.total_seats) * 100.0;
    if (p2.predicted_occupancy_pct >= booked_pct) {
        printf("  [PASS] Test 02: Invariant preserved: Predicted (%.1f%%) >= Booked (%.1f%%)\n",
               p2.predicted_occupancy_pct, booked_pct);
        passed++;
    } else {
        printf("  [FAIL] Test 02: Invariant violated: Predicted < Booked!\n");
    }

    /* Test 3: Off-Peak Multiplier Check */
    double offpeak_mult = crowd_calculate_peak_multiplier("23:30", 0);
    if (offpeak_mult < 1.0) {
        printf("  [PASS] Test 03: Off-peak multiplier reduces demand (factor = %.2fx)\n", offpeak_mult);
        passed++;
    } else {
        printf("  [FAIL] Test 03: Off-peak multiplier expected < 1.0, got %.2f\n", offpeak_mult);
    }

    /* Test 4: Peak-Hour Morning Rush Multiplier */
    double peak_mult = crowd_calculate_peak_multiplier("08:15", 1);
    if (peak_mult > 1.25) {
        printf("  [PASS] Test 04: Peak hour multiplier detects rush period (factor = %.2fx)\n", peak_mult);
        passed++;
    } else {
        printf("  [FAIL] Test 04: Peak multiplier too low: %.2f\n", peak_mult);
    }

    /* Test 5: Concession Voucher Validation (SENIOR50) */
    ConcessionVoucher v_sen;
    if (concession_validate_voucher("SENIOR50", &v_sen) && v_sen.discount_pct == 50.0) {
        printf("  [PASS] Test 05: Concession SENIOR50 voucher verified (50%% subsidy)\n");
        passed++;
    } else {
        printf("  [FAIL] Test 05: SENIOR50 validation failed\n");
    }

    /* Test 6: Fare Math & Discount Calculation */
    double orig_f = 0.0, disc_f = 0.0;
    double final_f = concession_calculate_fare(400.0, 1.25, "STUDENT25", &orig_f, &disc_f);
    if (fabs(orig_f - 500.0) < 1.0 && fabs(disc_f - 125.0) < 1.0 && fabs(final_f - 375.0) < 1.0) {
        printf("  [PASS] Test 06: Concession fare calculation accurate (Orig: 500, Disc: 125, Net: 375)\n");
        passed++;
    } else {
        printf("  [FAIL] Test 06: Fare calculation mismatch: Orig=%.1f, Disc=%.1f, Final=%.1f\n", orig_f, disc_f, final_f);
    }

    /* Test 7: Double-Booking Seat Prevention */
    bool booked_4 = db_is_seat_booked(db, 1, 4);
    bool booked_empty = db_is_seat_booked(db, 1, 39);
    if (booked_4 && !booked_empty) {
        printf("  [PASS] Test 07: Seat collision detection: Seat 4 occupied, Seat 39 available\n");
        passed++;
    } else {
        printf("  [FAIL] Test 07: Seat booking state check failed\n");
    }

    /* Test 8: Travel Search by Route */
    int results[MAX_TRIPS];
    int matches = travel_search_trips(db, "Delhi", "Chandigarh", results, MAX_TRIPS);
    if (matches > 0) {
        printf("  [PASS] Test 08: Transit route search retrieved %d scheduled departures for Delhi -> Chandigarh\n", matches);
        passed++;
    } else {
        printf("  [FAIL] Test 08: Transit route search returned 0 departures\n");
    }

    /* Test 9: Ticket PNR & Verification Token Lookup */
    Booking* b_found = db_find_booking_by_pnr(db, "ET-882101");
    if (b_found && strcmp(b_found->passenger_name, "Aryan Sharma") == 0) {
        printf("  [PASS] Test 09: PNR query & digital security token lookup successful for Aryan Sharma\n");
        passed++;
    } else {
        printf("  [FAIL] Test 09: PNR lookup failed\n");
    }

    /* Test 10: Multi-Role Authentication System */
    User* u_p = db_find_user_by_username(db, "aryan");
    User* u_d = db_find_user_by_username(db, "driver");
    User* u_c = db_find_user_by_username(db, "conductor");
    User* u_a = db_find_user_by_username(db, "admin");

    if (u_p && u_p->role == ROLE_PASSENGER &&
        u_d && u_d->role == ROLE_DRIVER &&
        u_c && u_c->role == ROLE_CONDUCTOR &&
        u_a && u_a->role == ROLE_ADMIN) {
        printf("  [PASS] Test 10: RBAC User roles verified (Passenger, Driver, Conductor, Admin)\n");
        passed++;
    } else {
        printf("  [FAIL] Test 10: RBAC roles check failed\n");
    }

    printf("  ------------------------------------------------------------------------\n");
    printf("  SUMMARY: %d / %d Tests Passed (%.1f%% Success Rate)\n",
           passed, total, ((double)passed / (double)total) * 100.0);
    printf("  STATUS:  %s\n", (passed == total) ? "ALL TESTS PASSED [GREEN]" : "SOME TESTS FAILED");
    printf("  ========================================================================\n\n");

    return (passed == total) ? 0 : 1;
}
