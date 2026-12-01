#include "conductor_view.h"
#include "../backend/storage.h"
#include "ui.h"
#include <stdio.h>
#include <string.h>

void conductor_view_menu(Database* db) {
    while (1) {
        ui_clear_screen();
        ui_header("CONDUCTOR & TICKET INSPECTOR PORTAL");
        if (db->current_user) {
            printf("  Staff: %s | Role: Lead Ticket Inspector\n\n", db->current_user->name);
        }

        printf("  [1] Verify Digital Boarding Pass (PNR or Barcode Token)\n");
        printf("  [2] Mark Passenger as Boarded\n");
        printf("  [3] Real-Time Bus Vacancy & Walk-In Seat Finder\n");
        printf("  [4] View Bus Passenger Manifest\n");
        printf("  [0] Log Out\n");
        ui_separator();

        int choice = ui_get_int("Select an option", 0, 4);
        if (choice == 0) break;

        if (choice == 1 || choice == 2) {
            ui_clear_screen();
            ui_header(choice == 1 ? "VERIFY DIGITAL TICKET" : "BOARD PASSENGER");

            char search_str[64];
            ui_get_string("Enter Ticket PNR or Barcode Token (e.g. ET-882101 or TOK-DEL-8821)", search_str, sizeof(search_str));

            Booking* b = db_find_booking_by_pnr(db, search_str);
            if (!b) {
                b = db_find_booking_by_token(db, search_str);
            }

            if (!b) {
                printf("\n  [!] INVALID TICKET: No confirmed booking matches '%s'.\n", search_str);
                ui_pause();
                continue;
            }

            Trip* t = db_find_trip_by_id(db, b->trip_id);

            printf("\n  ========================== DIGITAL TICKET VERIFIED ==========================\n");
            printf("  PNR:             %s\n", b->pnr);
            printf("  PASSENGER NAME:  %s  (Phone: %s)\n", b->passenger_name, b->passenger_phone);
            printf("  SEAT NUMBER:     SEAT #%d\n", b->seat_number);
            printf("  ROUTE & TRIP:    %s (%s -> %s)\n", t ? t->trip_code : "?", b->from_stop, b->to_stop);
            printf("  BOARDING STATUS: %s\n", b->is_boarded ? "[ALREADY BOARDED]" : "[VALID - NOT YET BOARDED]");
            printf("  SECURITY TOKEN:  %s\n", b->verification_token);
            printf("  FARE COLLECTED:  Rs. %.2f (%s Concession)\n", b->final_fare, b->concession_code);
            printf("  =============================================================================\n");

            if (!b->is_boarded) {
                if (choice == 2 || ui_confirm("\n  Mark passenger as successfully BOARDED?")) {
                    b->is_boarded = true;
                    storage_save_all(db);
                    printf("  [SUCCESS] Passenger verified and checked in! Seat #%d marked active.\n", b->seat_number);
                }
            } else {
                printf("  [i] Note: Passenger has already been verified for this departure.\n");
            }
            ui_pause();
        }
        else if (choice == 3) {
            ui_clear_screen();
            ui_header("WALK-IN SEAT ALLOCATION & VACANCY");

            char trip_code[32];
            ui_get_string("Enter Trip Code", trip_code, sizeof(trip_code));

            Trip* t = NULL;
            for (int i = 0; i < db->trip_count; i++) {
                if (strcmp(db->trips[i].trip_code, trip_code) == 0) {
                    t = &db->trips[i];
                    break;
                }
            }

            if (!t) {
                printf("  [!] Trip not found.\n");
                ui_pause();
                continue;
            }

            Bus* b = db_find_bus_by_id(db, t->bus_id);
            int total = b ? b->total_seats : 40;
            int booked_count = db_count_trip_bookings(db, t->id);

            int occupied[MAX_SEATS_PER_BUS];
            int occ_count = db_get_occupied_seats(db, t->id, occupied, MAX_SEATS_PER_BUS);

            ui_draw_seat_map(total, occupied, occ_count, 0);

            printf("  Occupancy Summary: %d / %d Seats Booked (%d Empty Seats Remaining)\n",
                   booked_count, total, total - booked_count);

            printf("\n  List of Empty Seats for Walk-In Passengers:\n  ");
            int printed = 0;
            for (int s = 1; s <= total; s++) {
                if (!db_is_seat_booked(db, t->id, s)) {
                    printf("[%02d] ", s);
                    printed++;
                    if (printed % 10 == 0) printf("\n  ");
                }
            }
            printf("\n\n");
            ui_pause();
        }
        else if (choice == 4) {
            ui_clear_screen();
            ui_header("FULL PASSENGER MANIFEST");

            char trip_code[32];
            ui_get_string("Enter Trip Code", trip_code, sizeof(trip_code));

            int found_trip_id = -1;
            for (int i = 0; i < db->trip_count; i++) {
                if (strcmp(db->trips[i].trip_code, trip_code) == 0) {
                    found_trip_id = db->trips[i].id;
                    break;
                }
            }

            if (found_trip_id == -1) {
                printf("  [!] Trip not found.\n");
                ui_pause();
                continue;
            }

            printf("\n  ============================ PASSENGER MANIFEST ============================\n");
            printf("  SEAT | PNR NUMBER | PASSENGER NAME         | FROM -> TO           | BOARDED\n");
            printf("  -----+------------+------------------------+----------------------+---------\n");

            for (int i = 0; i < db->booking_count; i++) {
                const Booking* bk = &db->bookings[i];
                if (bk->trip_id == found_trip_id && !bk->is_cancelled) {
                    char sector[28];
                    snprintf(sector, sizeof(sector), "%s->%s", bk->from_stop, bk->to_stop);
                    sector[20] = '\0';

                    printf("  #%-3d | %-10s | %-22s | %-20s | %s\n",
                           bk->seat_number, bk->pnr, bk->passenger_name, sector,
                           bk->is_boarded ? "YES" : "NO");
                }
            }
            printf("  ============================================================================\n");
            ui_pause();
        }
    }
}
