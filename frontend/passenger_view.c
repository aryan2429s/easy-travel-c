#include "passenger_view.h"
#include "../backend/travel_planner.h"
#include "../backend/crowd_engine.h"
#include "../backend/concession.h"
#include "../backend/storage.h"
#include "ui.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static void passenger_search_and_book(Database* db) {
    ui_clear_screen();
    ui_header("SEARCH BUSES & LIVE CROWD FORECAST");

    char origin[64], dest[64];
    ui_get_string("Enter Origin City / Depot (or press ENTER for all)", origin, sizeof(origin));
    ui_get_string("Enter Destination City (or press ENTER for all)", dest, sizeof(dest));

    int trip_matches[MAX_TRIPS];
    int match_count = travel_search_trips(db, origin, dest, trip_matches, MAX_TRIPS);

    if (match_count == 0) {
        printf("\n  [!] No scheduled buses found for '%s' -> '%s'.\n", origin, dest);
        ui_pause();
        return;
    }

    printf("\n  Choose Sorting Option for Commuter Comfort:\n");
    printf("    [1] Least Crowded First (Smart Travel Recommendation)\n");
    printf("    [2] Cheapest Fare First (Budget-Friendly)\n");
    printf("    [3] Earliest Departure First\n");
    int sort_choice = ui_get_int("Select sorting option", 1, 3);

    if (sort_choice == 1) {
        travel_sort_by_occupancy(db, trip_matches, match_count);
    } else if (sort_choice == 2) {
        travel_sort_by_fare(db, trip_matches, match_count);
    } else {
        travel_sort_by_time(db, trip_matches, match_count);
    }

    printf("\n  ================================ SCHEDULED DEPARTURES ================================\n");
    printf("  #  | TIME  | ROUTE CODE  | OPERATOR / BUS TYPE           | FARE   | CROWD FORECAST  | AVAIL\n");
    printf("  ---+-------+-------------+-------------------------------+--------+-----------------+------\n");

    for (int i = 0; i < match_count; i++) {
        const Trip* t = &db->trips[trip_matches[i]];
        Route* r = db_find_route_by_id(db, t->route_id);
        Bus* b = db_find_bus_by_id(db, t->bus_id);
        CrowdPrediction pred = crowd_predict_trip(db, t);

        double est_fare = t->base_fare * (b ? b->fare_multiplier : 1.0);

        printf("  %02d | %-5s | %-11s | %-29s | Rs.%4.0f | %-15s | %2d/%2d\n",
               i + 1,
               t->departure_time,
               r ? r->route_code : "N/A",
               b ? b->operator_name : "Standard Fleet",
               est_fare,
               pred.crowd_label,
               pred.estimated_seats_available,
               pred.total_seats);
    }
    printf("  ======================================================================================\n");

    printf("\n  Actions:\n");
    printf("    [1 - %d] Select Bus for Details, Itinerary & Seat Booking\n", match_count);
    printf("    [ 0 ] Return to Passenger Menu\n");
    int sel = ui_get_int("Enter selection", 0, match_count);
    if (sel == 0) return;

    const Trip* selected_trip = &db->trips[trip_matches[sel - 1]];
    Route* selected_route = db_find_route_by_id(db, selected_trip->route_id);
    Bus* selected_bus = db_find_bus_by_id(db, selected_trip->bus_id);

    ui_clear_screen();
    ui_header("TRIP DETAILS & COMMUTER ADVISORY");
    travel_print_itinerary(selected_route, selected_trip);

    CrowdPrediction cp = crowd_predict_trip(db, selected_trip);
    crowd_print_card(&cp, selected_bus);

    if (!ui_confirm("\n  Proceed to Interactive Seat Selection?")) {
        return;
    }

    int occupied_seats[MAX_SEATS_PER_BUS];
    int occ_count = db_get_occupied_seats(db, selected_trip->id, occupied_seats, MAX_SEATS_PER_BUS);

    int total_seats = selected_bus ? selected_bus->total_seats : 40;
    ui_draw_seat_map(total_seats, occupied_seats, occ_count, 0);

    int chosen_seat = 0;
    while (1) {
        chosen_seat = ui_get_int("Enter preferred seat number", 1, total_seats);
        if (db_is_seat_booked(db, selected_trip->id, chosen_seat)) {
            printf("  [!] Seat %d is already booked. Please choose an available seat marked with [XX].\n", chosen_seat);
        } else {
            break;
        }
    }

    ui_draw_seat_map(total_seats, occupied_seats, occ_count, chosen_seat);
    printf("  [+] Seat #%d selected!\n", chosen_seat);

    printf("\n  Available Boarding Stops on Route:\n");
    for (int s = 0; s < selected_route->num_stops; s++) {
        printf("    [%d] %s (%.1f km)\n", s + 1, selected_route->stops[s].name, selected_route->stops[s].distance_km);
    }
    int board_idx = ui_get_int("Select boarding stop", 1, selected_route->num_stops) - 1;
    int drop_idx = ui_get_int("Select destination drop stop", board_idx + 1, selected_route->num_stops) - 1;

    double orig_fare = 0.0, disc_amount = 0.0;
    double bus_mult = selected_bus ? selected_bus->fare_multiplier : 1.0;
    double base_fare = selected_trip->base_fare;

    char voucher_code[16] = "NONE";
    printf("\n  Would you like to apply an Official Government Concession / Voucher?");
    printf("\n  (Codes: SENIOR50, MAHILA30, STUDENT25, DEFENCE40, EASYWINTER)\n");
    if (ui_confirm("Apply concession voucher code?")) {
        ui_get_string("Enter Voucher Code", voucher_code, sizeof(voucher_code));
        ConcessionVoucher v;
        if (concession_validate_voucher(voucher_code, &v)) {
            printf("  [SUCCESS] Applied voucher: %s (%2.0f%% Discount)!\n", v.name, v.discount_pct);
        } else {
            printf("  [!] Invalid voucher code. Continuing with standard fare.\n");
            strcpy(voucher_code, "NONE");
        }
    }

    double final_fare = concession_calculate_fare(base_fare, bus_mult, voucher_code, &orig_fare, &disc_amount);

    printf("\n  ------------------------------------------------------------------------\n");
    printf("  BOOKING SUMMARY:\n");
    printf("    Trip:       %s (%s at %s)\n", selected_trip->trip_code, selected_trip->departure_date, selected_trip->departure_time);
    printf("    Seat:       #%d\n", chosen_seat);
    printf("    Boarding:   %s -> %s\n", selected_route->stops[board_idx].name, selected_route->stops[drop_idx].name);
    printf("    Base Fare:  Rs. %.2f\n", orig_fare);
    printf("    Discount:  -Rs. %.2f\n", disc_amount);
    printf("    Total Fare: Rs. %.2f\n", final_fare);
    printf("  ------------------------------------------------------------------------\n");

    if (!ui_confirm("Confirm reservation and generate Boarding Pass?")) {
        printf("  Booking cancelled by user.\n");
        ui_pause();
        return;
    }

    Booking new_booking;
    memset(&new_booking, 0, sizeof(Booking));
    new_booking.id = db->booking_count + 1;

    int rand_val = (int)time(NULL) % 90000 + 10000;
    snprintf(new_booking.pnr, sizeof(new_booking.pnr), "ET-%d", rand_val);
    snprintf(new_booking.verification_token, sizeof(new_booking.verification_token), "TOK-%s-%04d",
             selected_route->route_code, rand_val % 10000);

    new_booking.trip_id = selected_trip->id;
    new_booking.user_id = db->current_user ? db->current_user->id : 0;
    if (db->current_user) {
        snprintf(new_booking.passenger_name, sizeof(new_booking.passenger_name), "%s", db->current_user->name);
        snprintf(new_booking.passenger_phone, sizeof(new_booking.passenger_phone), "%s", db->current_user->phone);
    } else {
        snprintf(new_booking.passenger_name, sizeof(new_booking.passenger_name), "Passenger");
        snprintf(new_booking.passenger_phone, sizeof(new_booking.passenger_phone), "9999999999");
    }
    new_booking.seat_number = chosen_seat;
    snprintf(new_booking.from_stop, sizeof(new_booking.from_stop), "%s", selected_route->stops[board_idx].name);
    snprintf(new_booking.to_stop, sizeof(new_booking.to_stop), "%s", selected_route->stops[drop_idx].name);
    new_booking.original_fare = orig_fare;
    new_booking.discount_amount = disc_amount;
    new_booking.final_fare = final_fare;
    snprintf(new_booking.concession_code, sizeof(new_booking.concession_code), "%s", voucher_code);

    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    strftime(new_booking.booking_time, sizeof(new_booking.booking_time), "%Y-%m-%d %H:%M", tm_info);

    new_booking.is_boarded = false;
    new_booking.is_cancelled = false;

    db->bookings[db->booking_count++] = new_booking;
    storage_save_all(db);

    ui_clear_screen();
    printf("\n  [+] RESERVATION CONFIRMED SUCCESSFULLY!\n");
    ui_print_ticket(&new_booking, selected_trip, selected_route, selected_bus);
    ui_pause();
}

static void passenger_view_my_bookings(Database* db) {
    ui_clear_screen();
    ui_header("MY BOOKINGS & DIGITAL TICKETS");

    int user_id = db->current_user ? db->current_user->id : 0;
    int count = 0;
    int booking_indices[MAX_BOOKINGS];

    for (int i = 0; i < db->booking_count; i++) {
        if (db->bookings[i].user_id == user_id && !db->bookings[i].is_cancelled) {
            booking_indices[count++] = i;
        }
    }

    if (count == 0) {
        printf("\n  [i] You have no active bus reservations.\n");
        ui_pause();
        return;
    }

    printf("\n  ================================ YOUR ACTIVE TICKETS ================================\n");
    printf("  #  | PNR NUMBER | TRIP CODE      | SEAT | ROUTE SECTOR                  | FARE PAID | STATUS\n");
    printf("  ---+------------+----------------+------+-------------------------------+-----------+---------\n");

    for (int i = 0; i < count; i++) {
        const Booking* b = &db->bookings[booking_indices[i]];
        Trip* t = db_find_trip_by_id(db, b->trip_id);
        char sector[64];
        snprintf(sector, sizeof(sector), "%s -> %s", b->from_stop, b->to_stop);
        sector[29] = '\0';

        printf("  %02d | %-10s | %-14s | #%-3d | %-29s | Rs.%6.2f | %s\n",
               i + 1, b->pnr, t ? t->trip_code : "N/A", b->seat_number, sector, b->final_fare,
               b->is_boarded ? "BOARDED" : "CONFIRMED");
    }
    printf("  =====================================================================================\n");

    printf("\n  Options:\n");
    printf("    [1 - %d] View / Print Complete Digital Boarding Pass\n", count);
    printf("    [ 0 ] Return to Menu\n");
    int sel = ui_get_int("Enter selection", 0, count);
    if (sel == 0) return;

    const Booking* sel_b = &db->bookings[booking_indices[sel - 1]];
    Trip* sel_t = db_find_trip_by_id(db, sel_b->trip_id);
    Route* sel_r = sel_t ? db_find_route_by_id(db, sel_t->route_id) : NULL;
    Bus* sel_bus = sel_t ? db_find_bus_by_id(db, sel_t->bus_id) : NULL;

    ui_clear_screen();
    ui_print_ticket(sel_b, sel_t, sel_r, sel_bus);
    ui_pause();
}

static void passenger_cancel_booking(Database* db) {
    ui_clear_screen();
    ui_header("CANCEL BOOKING & INSTANT REFUND");

    char pnr[32];
    ui_get_string("Enter PNR Number to Cancel", pnr, sizeof(pnr));

    Booking* b = db_find_booking_by_pnr(db, pnr);
    if (!b) {
        printf("\n  [!] No active booking found with PNR '%s'.\n", pnr);
        ui_pause();
        return;
    }

    if (b->is_boarded) {
        printf("\n  [!] Cannot cancel ticket: Passenger has already boarded the bus.\n");
        ui_pause();
        return;
    }

    double refund_amount = b->final_fare * 0.90;
    double cancellation_charge = b->final_fare * 0.10;

    printf("\n  Booking Found:\n");
    printf("    PNR:          %s\n", b->pnr);
    printf("    Passenger:    %s\n", b->passenger_name);
    printf("    Seat Number:  #%d\n", b->seat_number);
    printf("    Fare Paid:    Rs. %.2f\n", b->final_fare);
    printf("    Cancellation: Rs. %.2f (10%% standard charge)\n", cancellation_charge);
    printf("    Net Refund:   Rs. %.2f\n", refund_amount);

    if (ui_confirm("\n  Are you sure you want to cancel this booking?")) {
        b->is_cancelled = true;
        storage_save_all(db);
        printf("\n  [SUCCESS] Booking %s cancelled. Seat #%d is now freed up for other commuters.\n", b->pnr, b->seat_number);
        printf("  [REFUND] Rs. %.2f credited back to original payment mode.\n", refund_amount);
    } else {
        printf("\n  Cancellation aborted.\n");
    }
    ui_pause();
}

void passenger_view_menu(Database* db) {
    while (1) {
        ui_clear_screen();
        ui_header("COMMUTER PASSENGER PORTAL");
        if (db->current_user) {
            printf("  Welcome, %s! [Concession: %s]\n\n",
                   db->current_user->name, concession_to_string(db->current_user->concession));
        }

        printf("  [1] Search Buses & Real-Time Crowd Prediction (Book Seat)\n");
        printf("  [2] My Bookings & Digital Boarding Passes\n");
        printf("  [3] Cancel a Booking (Refund Calculation)\n");
        printf("  [4] View Government Road Advisories & Fog Bulletins\n");
        printf("  [5] View Government Concession & Voucher Catalog\n");
        printf("  [0] Log Out\n");
        ui_separator();

        int choice = ui_get_int("Select an option", 0, 5);
        if (choice == 0) break;

        switch (choice) {
            case 1: passenger_search_and_book(db); break;
            case 2: passenger_view_my_bookings(db); break;
            case 3: passenger_cancel_booking(db); break;
            case 4:
                ui_clear_screen();
                ui_print_notices(db->notices, db->notice_count);
                ui_pause();
                break;
            case 5:
                ui_clear_screen();
                concession_display_catalog();
                ui_pause();
                break;
        }
    }
}
