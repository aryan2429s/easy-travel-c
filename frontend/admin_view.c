#include "admin_view.h"
#include "../backend/crowd_engine.h"
#include "../backend/storage.h"
#include "ui.h"
#include <stdio.h>
#include <string.h>

static void admin_manage_buses(Database* db) {
    ui_clear_screen();
    ui_header("FLEET MANAGEMENT");

    printf("  ================================ CURRENT FLEET ================================\n");
    printf("  ID | BUS NUMBER    | OPERATOR NAME                 | TYPE           | SEATS | STATUS\n");
    printf("  ---+---------------+-------------------------------+----------------+-------+--------\n");
    for (int i = 0; i < db->bus_count; i++) {
        const Bus* b = &db->buses[i];
        printf("  %02d | %-13s | %-29s | %-14s | %-5d | %s\n",
               b->id, b->bus_number, b->operator_name,
               bus_type_to_string(b->type), b->total_seats,
               b->is_active ? "ACTIVE" : "INACTIVE");
    }
    printf("  ===============================================================================\n");

    printf("\n  [1] Add New Bus to Fleet\n");
    printf("  [2] Toggle Bus Active / Inactive Status\n");
    printf("  [0] Back\n");
    int choice = ui_get_int("Enter option", 0, 2);

    if (choice == 1) {
        if (db->bus_count >= MAX_BUSES) {
            printf("  [!] Maximum bus fleet capacity reached.\n");
            ui_pause();
            return;
        }
        Bus b;
        memset(&b, 0, sizeof(Bus));
        b.id = db->bus_count + 1;
        ui_get_string("Enter Bus Plate Number (e.g. DL-01-AB-1234)", b.bus_number, sizeof(b.bus_number));
        ui_get_string("Enter Operator Name (e.g. State Roadways / Electric EV)", b.operator_name, sizeof(b.operator_name));

        printf("  Select Bus Category:\n");
        printf("    [1] Govt State Ordinary (1.0x Fare)\n");
        printf("    [2] Govt Express / Janrath AC (1.2x Fare)\n");
        printf("    [3] Volvo AC Luxury Sleeper (1.7x Fare)\n");
        printf("    [4] Electric Green EV (1.5x Fare)\n");
        int type_ch = ui_get_int("Select category", 1, 4);
        b.type = (BusType)type_ch;

        if (b.type == BUS_GOVT_ORDINARY) b.fare_multiplier = 1.0;
        else if (b.type == BUS_GOVT_EXPRESS) b.fare_multiplier = 1.20;
        else if (b.type == BUS_VOLVO_LUXURY) b.fare_multiplier = 1.70;
        else b.fare_multiplier = 1.50;

        b.total_seats = ui_get_int("Enter total seating capacity", 20, 60);
        b.is_active = true;

        db->buses[db->bus_count++] = b;
        storage_save_all(db);
        printf("  [+] Bus %s successfully added to fleet!\n", b.bus_number);
        ui_pause();
    }
    else if (choice == 2) {
        int id = ui_get_int("Enter Bus ID to toggle", 1, db->bus_count);
        Bus* b = db_find_bus_by_id(db, id);
        if (b) {
            b->is_active = !b->is_active;
            storage_save_all(db);
            printf("  [+] Bus %s status changed to %s.\n", b->bus_number, b->is_active ? "ACTIVE" : "INACTIVE");
        }
        ui_pause();
    }
}

static void admin_manage_routes(Database* db) {
    ui_clear_screen();
    ui_header("ROUTE CORRIDOR MANAGEMENT");

    printf("  ================================ ACTIVE ROUTES ================================\n");
    printf("  ID | ROUTE CODE  | ORIGIN DEPOT                 | DESTINATION TERMINAL         | KM\n");
    printf("  ---+-------------+------------------------------+------------------------------+-------\n");
    for (int i = 0; i < db->route_count; i++) {
        const Route* r = &db->routes[i];
        printf("  %02d | %-11s | %-28s | %-28s | %5.1f\n",
               r->id, r->route_code, r->origin, r->destination, r->total_distance_km);
    }
    printf("  ===============================================================================\n");

    printf("\n  [1] View Route Intermediate Stops\n");
    printf("  [2] Add New Transit Route\n");
    printf("  [0] Back\n");
    int choice = ui_get_int("Enter option", 0, 2);

    if (choice == 1) {
        int id = ui_get_int("Enter Route ID", 1, db->route_count);
        Route* r = db_find_route_by_id(db, id);
        if (r) {
            printf("\n  Intermediate Stations for %s (%s -> %s):\n", r->route_code, r->origin, r->destination);
            for (int s = 0; s < r->num_stops; s++) {
                printf("    Stop %d: %-25s | Distance: %5.1f km | Est. Time: +%d mins\n",
                       s + 1, r->stops[s].name, r->stops[s].distance_km, r->stops[s].eta_minutes);
            }
        }
        ui_pause();
    }
    else if (choice == 2) {
        if (db->route_count >= MAX_ROUTES) {
            printf("  [!] Maximum route limit reached.\n");
            ui_pause();
            return;
        }
        Route r;
        memset(&r, 0, sizeof(Route));
        r.id = db->route_count + 1;
        ui_get_string("Enter Route Code (e.g. RT-DEL-AGR)", r.route_code, sizeof(r.route_code));
        ui_get_string("Enter Origin Terminal", r.origin, sizeof(r.origin));
        ui_get_string("Enter Destination Terminal", r.destination, sizeof(r.destination));
        r.total_distance_km = ui_get_double("Enter Total Distance in KM", 10.0, 2000.0);

        r.num_stops = ui_get_int("Enter number of intermediate stops (2-10)", 2, 10);
        for (int s = 0; s < r.num_stops; s++) {
            char prompt[64];
            snprintf(prompt, sizeof(prompt), "Stop #%d Name", s + 1);
            ui_get_string(prompt, r.stops[s].name, sizeof(r.stops[s].name));
            r.stops[s].distance_km = ui_get_double("  Distance from origin (km)", 0.0, r.total_distance_km);
            r.stops[s].eta_minutes = ui_get_int("  ETA minutes from departure", 0, 1440);
        }
        r.is_active = true;

        db->routes[db->route_count++] = r;
        storage_save_all(db);
        printf("  [+] Route %s added successfully!\n", r.route_code);
        ui_pause();
    }
}

static void admin_schedule_trip(Database* db) {
    ui_clear_screen();
    ui_header("SCHEDULE NEW BUS TRIP");

    if (db->trip_count >= MAX_TRIPS) {
        printf("  [!] Trip schedule registry is full.\n");
        ui_pause();
        return;
    }

    Trip t;
    memset(&t, 0, sizeof(Trip));
    t.id = db->trip_count + 1;
    ui_get_string("Enter Trip Code (e.g. TRIP-DEL-CHD-2000)", t.trip_code, sizeof(t.trip_code));
    t.route_id = ui_get_int("Enter Route ID", 1, db->route_count);
    t.bus_id = ui_get_int("Enter Bus ID", 1, db->bus_count);
    t.driver_id = 3;
    ui_get_string("Enter Departure Date (YYYY-MM-DD)", t.departure_date, sizeof(t.departure_date));
    ui_get_string("Enter Departure Time (HH:MM e.g. 09:30)", t.departure_time, sizeof(t.departure_time));
    t.base_fare = ui_get_double("Enter Base Ticket Fare (Rs.)", 50.0, 5000.0);
    t.status = TRIP_SCHEDULED;
    t.current_stop_idx = 0;
    t.delay_minutes = 0;
    t.historical_avg_pct = 65.0;
    t.sample_count = 20;

    db->trips[db->trip_count++] = t;
    storage_save_all(db);
    printf("  [+] Trip %s scheduled successfully!\n", t.trip_code);
    ui_pause();
}

static void admin_analytics_dashboard(Database* db) {
    ui_clear_screen();
    ui_header("CROWD & TRANSIT ANALYTICS DASHBOARD");

    int total_seats_all = 0;
    int total_booked_all = 0;
    double total_revenue = 0.0;
    int crowd_counts[4] = {0, 0, 0, 0};

    for (int i = 0; i < db->trip_count; i++) {
        const Trip* t = &db->trips[i];
        Bus* b = db_find_bus_by_id(db, t->bus_id);
        int cap = b ? b->total_seats : 40;
        int bk = db_count_trip_bookings(db, t->id);

        total_seats_all += cap;
        total_booked_all += bk;

        CrowdPrediction cp = crowd_predict_trip(db, t);
        if (cp.crowd_level == CROWD_LOW) crowd_counts[0]++;
        else if (cp.crowd_level == CROWD_MEDIUM) crowd_counts[1]++;
        else if (cp.crowd_level == CROWD_HIGH) crowd_counts[2]++;
        else if (cp.crowd_level == CROWD_FULL) crowd_counts[3]++;
    }

    for (int i = 0; i < db->booking_count; i++) {
        if (!db->bookings[i].is_cancelled) {
            total_revenue += db->bookings[i].final_fare;
        }
    }

    double fleet_occupancy = total_seats_all > 0 ? ((double)total_booked_all / (double)total_seats_all) * 100.0 : 0.0;

    printf("  =============================== FLEET PERFORMANCE ===============================\n");
    printf("  Total Active Fleet Buses:        %d\n", db->bus_count);
    printf("  Total Operational Routes:        %d\n", db->route_count);
    printf("  Total Scheduled Trips:           %d\n", db->trip_count);
    printf("  Confirmed Passenger Bookings:    %d\n", total_booked_all);
    printf("  Overall Fleet Occupancy Rate:    %5.1f%%\n", fleet_occupancy);
    printf("  Total Revenue Collected:         Rs. %.2f\n", total_revenue);
    printf("  ---------------------------------------------------------------------------------\n");
    printf("  REAL-TIME CROWD DISTRIBUTION ACROSS TRIPS:\n");
    printf("    [LOW]    Comfortable Trips (<40%%):           %2d departures\n", crowd_counts[0]);
    printf("    [MEDIUM] Moderate Occupancy Trips (40-75%%):   %2d departures\n", crowd_counts[1]);
    printf("    [HIGH]   Peak Rush Trips (76-94%%):            %2d departures [ACTION RECOMMENDED: ADD RELIEF BUS]\n", crowd_counts[2]);
    printf("    [FULL]   Sold-Out / High Density (>=95%%):     %2d departures [CAPACITY EXCEEDED]\n", crowd_counts[3]);
    printf("  =================================================================================\n\n");
    ui_pause();
}

static void admin_post_notice(Database* db) {
    ui_clear_screen();
    ui_header("POST HIGHWAY ADVISORY / TRANSIT CIRCULAR");

    if (db->notice_count >= MAX_NOTICES) {
        printf("  [!] Maximum notices reached.\n");
        ui_pause();
        return;
    }

    Notice n;
    memset(&n, 0, sizeof(Notice));
    n.id = db->notice_count + 1;
    strcpy(n.date, "2026-11-29");
    ui_get_string("Enter Issuing Authority (e.g. MoRTH / NHAI / State Depot)", n.department, sizeof(n.department));
    ui_get_string("Enter Bulletin Title", n.title, sizeof(n.title));
    ui_get_string("Enter Circular Text", n.message, sizeof(n.message));

    printf("  Select Severity Level:\n");
    printf("    [1] INFO (General Public Announcement)\n");
    printf("    [2] WARNING (Weather / Fog / Delay Advisory)\n");
    printf("    [3] ALERT (Emergency / Road Closure)\n");
    int sev = ui_get_int("Select level", 1, 3);
    n.severity = (NoticeSeverity)sev;

    db->notices[db->notice_count++] = n;
    storage_save_all(db);
    printf("  [+] Notice published live to all commuter portals!\n");
    ui_pause();
}

void admin_view_menu(Database* db) {
    while (1) {
        ui_clear_screen();
        ui_header("CENTRAL COMMAND CENTER (ADMIN)");

        printf("  [1] Fleet Management (Add / Toggle Buses)\n");
        printf("  [2] Route Corridor Management (Add / View Routes & Stops)\n");
        printf("  [3] Schedule New Bus Departure\n");
        printf("  [4] Transit Analytics & Crowd Heatmap Dashboard\n");
        printf("  [5] Post Highway Advisory / Government Safety Notice\n");
        printf("  [6] View All System Bookings\n");
        printf("  [0] Log Out\n");
        ui_separator();

        int choice = ui_get_int("Select an option", 0, 6);
        if (choice == 0) break;

        switch (choice) {
            case 1: admin_manage_buses(db); break;
            case 2: admin_manage_routes(db); break;
            case 3: admin_schedule_trip(db); break;
            case 4: admin_analytics_dashboard(db); break;
            case 5: admin_post_notice(db); break;
            case 6: {
                ui_clear_screen();
                ui_header("ALL BOOKINGS IN REGISTRY");
                printf("  ================================ ALL SYSTEM BOOKINGS ================================\n");
                printf("  PNR       | TRIP            | SEAT | PASSENGER NAME         | FARE    | STATUS\n");
                printf("  ----------+-----------------+------+------------------------+---------+-------------\n");
                for (int i = 0; i < db->booking_count; i++) {
                    const Booking* b = &db->bookings[i];
                    Trip* t = db_find_trip_by_id(db, b->trip_id);
                    printf("  %-9s | %-15s | #%-3d | %-22s | Rs.%5.0f | %s\n",
                           b->pnr, t ? t->trip_code : "?", b->seat_number,
                           b->passenger_name, b->final_fare,
                           b->is_cancelled ? "CANCELLED" : (b->is_boarded ? "BOARDED" : "CONFIRMED"));
                }
                printf("  =====================================================================================\n");
                ui_pause();
                break;
            }
        }
    }
}
