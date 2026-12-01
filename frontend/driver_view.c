#include "driver_view.h"
#include "../backend/storage.h"
#include "../backend/travel_planner.h"
#include "ui.h"
#include <stdio.h>
#include <string.h>

void driver_view_menu(Database* db) {
    while (1) {
        ui_clear_screen();
        ui_header("BUS PILOT / DRIVER COCKPIT PORTAL");
        if (db->current_user) {
            printf("  Pilot: %s  | Staff ID: %d | Dept: State Roadways Fleet\n\n",
                   db->current_user->name, db->current_user->id);
        }

        printf("  [1] View Today's Assigned Trips & Route Schedules\n");
        printf("  [2] Live Passenger Manifest & Seat Occupancy List\n");
        printf("  [3] Update Trip Progression (Mark Next Stop Reached)\n");
        printf("  [4] Report Transit Delay or Highway Incident\n");
        printf("  [0] Log Out\n");
        ui_separator();

        int choice = ui_get_int("Select an option", 0, 4);
        if (choice == 0) break;

        if (choice == 1) {
            ui_clear_screen();
            ui_header("ASSIGNED TRIPS & DEPARTURES");

            printf("  ================================ TODAY'S DEPARTURES ================================\n");
            printf("  TRIP CODE        | ROUTE CODE  | SECTOR                       | TIME  | STATUS     | OCC\n");
            printf("  -----------------+-------------+------------------------------+-------+------------+-----\n");

            for (int i = 0; i < db->trip_count; i++) {
                const Trip* t = &db->trips[i];
                Route* r = db_find_route_by_id(db, t->route_id);
                Bus* b = db_find_bus_by_id(db, t->bus_id);
                int booked = db_count_trip_bookings(db, t->id);
                int total = b ? b->total_seats : 40;

                char sector[160];
                snprintf(sector, sizeof(sector), "%s -> %s", r ? r->origin : "?", r ? r->destination : "?");
                sector[28] = '\0';

                printf("  %-16s | %-11s | %-28s | %-5s | %-10s | %2d/%2d\n",
                       t->trip_code, r ? r->route_code : "N/A", sector,
                       t->departure_time, trip_status_to_string(t->status), booked, total);
            }
            printf("  ====================================================================================\n");
            ui_pause();
        }
        else if (choice == 2) {
            ui_clear_screen();
            ui_header("PASSENGER MANIFEST");

            char trip_code[32];
            ui_get_string("Enter Trip Code (e.g. TRIP-DEL-CHD-0700)", trip_code, sizeof(trip_code));

            int found_trip_id = -1;
            for (int i = 0; i < db->trip_count; i++) {
                if (strcmp(db->trips[i].trip_code, trip_code) == 0) {
                    found_trip_id = db->trips[i].id;
                    break;
                }
            }

            if (found_trip_id == -1) {
                printf("  [!] Trip code not found.\n");
                ui_pause();
                continue;
            }

            printf("\n  ============================= PASSENGER BOARDING LIST =============================\n");
            printf("  SEAT | PNR NUMBER | PASSENGER NAME         | BOARDING FROM        | STATUS\n");
            printf("  -----+------------+------------------------+----------------------+----------------\n");

            int p_count = 0;
            for (int i = 0; i < db->booking_count; i++) {
                const Booking* b = &db->bookings[i];
                if (b->trip_id == found_trip_id && !b->is_cancelled) {
                    p_count++;
                    printf("  #%-3d | %-10s | %-22s | %-20s | %s\n",
                           b->seat_number, b->pnr, b->passenger_name, b->from_stop,
                           b->is_boarded ? "[BOARDED]" : "[NOT YET BOARDED]");
                }
            }

            if (p_count == 0) {
                printf("  No passenger bookings yet on this trip.\n");
            }
            printf("  ===================================================================================\n");
            ui_pause();
        }
        else if (choice == 3) {
            ui_clear_screen();
            ui_header("ROUTE PROGRESSION CONTROL");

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

            Route* r = db_find_route_by_id(db, t->route_id);
            travel_print_itinerary(r, t);

            printf("  Current Station Index: Stop #%d (%s)\n",
                   t->current_stop_idx + 1,
                   (r && t->current_stop_idx < r->num_stops) ? r->stops[t->current_stop_idx].name : "Depot");

            if (t->current_stop_idx + 1 < (r ? r->num_stops : 0)) {
                if (ui_confirm("Advance to next station?")) {
                    t->current_stop_idx++;
                    t->status = TRIP_IN_TRANSIT;
                    if (t->current_stop_idx == r->num_stops - 1) {
                        t->status = TRIP_COMPLETED;
                        printf("  [+] Final Destination Reached! Trip marked as COMPLETED.\n");
                    } else {
                        printf("  [+] Bus now marked arrived at Stop #%d: %s\n",
                               t->current_stop_idx + 1, r->stops[t->current_stop_idx].name);
                    }
                    storage_save_all(db);
                }
            } else {
                printf("  [i] Bus has already arrived at final destination.\n");
            }
            ui_pause();
        }
        else if (choice == 4) {
            ui_clear_screen();
            ui_header("REPORT DELAY OR HIGHWAY ALERT");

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

            int delay = ui_get_int("Enter estimated delay in minutes", 5, 240);
            t->delay_minutes += delay;
            printf("  [+] Delay of +%d minutes registered. Total trip delay: %d minutes.\n", delay, t->delay_minutes);

            if (ui_confirm("Broadcast highway advisory notice to all passengers?")) {
                if (db->notice_count < MAX_NOTICES) {
                    Notice n;
                    memset(&n, 0, sizeof(Notice));
                    n.id = db->notice_count + 1;
                    strcpy(n.date, "2026-11-29");
                    strcpy(n.department, "Live Highway Dispatch");
                    snprintf(n.title, sizeof(n.title), "Transit Delay on %s", t->trip_code);
                    snprintf(n.message, sizeof(n.message),
                             "Trip %s running %d min behind schedule due to road congestion/fog.",
                             t->trip_code, t->delay_minutes);
                    n.severity = NOTICE_WARNING;
                    db->notices[db->notice_count++] = n;
                    printf("  [+] Passenger bulletin issued!\n");
                }
            }
            storage_save_all(db);
            ui_pause();
        }
    }
}
