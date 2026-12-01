#include "storage.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define MAKE_DIR(d) _mkdir(d)
#else
#include <sys/stat.h>
#include <sys/types.h>
#define MAKE_DIR(d) mkdir(d, 0777)
#endif

const char* bus_type_to_string(BusType type) {
    switch (type) {
        case BUS_GOVT_ORDINARY: return "Govt State Ordinary";
        case BUS_GOVT_EXPRESS:  return "Govt Express / Janrath";
        case BUS_VOLVO_LUXURY:  return "Volvo AC Luxury Sleeper";
        case BUS_ELECTRIC_EV:   return "NueGo Electric Green EV";
        default:                return "Standard Bus";
    }
}

const char* trip_status_to_string(TripStatus status) {
    switch (status) {
        case TRIP_SCHEDULED:  return "SCHEDULED";
        case TRIP_BOARDING:   return "BOARDING";
        case TRIP_IN_TRANSIT: return "IN TRANSIT";
        case TRIP_COMPLETED:  return "COMPLETED";
        case TRIP_CANCELLED:  return "CANCELLED";
        default:              return "UNKNOWN";
    }
}

const char* role_to_string(UserRole role) {
    switch (role) {
        case ROLE_PASSENGER: return "Passenger";
        case ROLE_DRIVER:    return "Bus Driver";
        case ROLE_CONDUCTOR: return "Conductor / TC";
        case ROLE_ADMIN:     return "System Administrator";
        default:             return "Guest";
    }
}

const char* concession_to_string(ConcessionType conc) {
    switch (conc) {
        case CONC_SENIOR:  return "Senior Citizen (50% Off)";
        case CONC_WOMEN:   return "Mahila Yatra (30% Off)";
        case CONC_STUDENT: return "Student Pass (25% Off)";
        case CONC_DEFENCE: return "Armed Forces (40% Off)";
        case CONC_WINTER:  return "Winter Special (15% Off)";
        default:           return "Standard / None";
    }
}

const char* severity_to_string(NoticeSeverity sev) {
    switch (sev) {
        case NOTICE_INFO:    return "INFO";
        case NOTICE_WARNING: return "WARNING";
        case NOTICE_ALERT:   return "ALERT";
        default:             return "NOTICE";
    }
}

User* db_find_user_by_username(Database* db, const char* username) {
    if (!db || !username) return NULL;
    for (int i = 0; i < db->user_count; i++) {
        if (strcmp(db->users[i].username, username) == 0) {
            return &db->users[i];
        }
    }
    return NULL;
}

User* db_find_user_by_id(Database* db, int id) {
    if (!db) return NULL;
    for (int i = 0; i < db->user_count; i++) {
        if (db->users[i].id == id) {
            return &db->users[i];
        }
    }
    return NULL;
}

Bus* db_find_bus_by_id(Database* db, int id) {
    if (!db) return NULL;
    for (int i = 0; i < db->bus_count; i++) {
        if (db->buses[i].id == id) {
            return &db->buses[i];
        }
    }
    return NULL;
}

Route* db_find_route_by_id(Database* db, int id) {
    if (!db) return NULL;
    for (int i = 0; i < db->route_count; i++) {
        if (db->routes[i].id == id) {
            return &db->routes[i];
        }
    }
    return NULL;
}

Trip* db_find_trip_by_id(Database* db, int id) {
    if (!db) return NULL;
    for (int i = 0; i < db->trip_count; i++) {
        if (db->trips[i].id == id) {
            return &db->trips[i];
        }
    }
    return NULL;
}

Booking* db_find_booking_by_pnr(Database* db, const char* pnr) {
    if (!db || !pnr) return NULL;
    for (int i = 0; i < db->booking_count; i++) {
        if (strcmp(db->bookings[i].pnr, pnr) == 0 && !db->bookings[i].is_cancelled) {
            return &db->bookings[i];
        }
    }
    return NULL;
}

Booking* db_find_booking_by_token(Database* db, const char* token) {
    if (!db || !token) return NULL;
    for (int i = 0; i < db->booking_count; i++) {
        if (strcmp(db->bookings[i].verification_token, token) == 0 && !db->bookings[i].is_cancelled) {
            return &db->bookings[i];
        }
    }
    return NULL;
}

int db_count_trip_bookings(const Database* db, int trip_id) {
    if (!db) return 0;
    int count = 0;
    for (int i = 0; i < db->booking_count; i++) {
        if (db->bookings[i].trip_id == trip_id && !db->bookings[i].is_cancelled) {
            count++;
        }
    }
    return count;
}

bool db_is_seat_booked(const Database* db, int trip_id, int seat_no) {
    if (!db) return false;
    for (int i = 0; i < db->booking_count; i++) {
        if (db->bookings[i].trip_id == trip_id &&
            db->bookings[i].seat_number == seat_no &&
            !db->bookings[i].is_cancelled) {
            return true;
        }
    }
    return false;
}

int db_get_occupied_seats(const Database* db, int trip_id, int* out_seats, int max_seats) {
    if (!db || !out_seats || max_seats <= 0) return 0;
    int count = 0;
    for (int i = 0; i < db->booking_count; i++) {
        if (db->bookings[i].trip_id == trip_id && !db->bookings[i].is_cancelled) {
            if (count < max_seats) {
                out_seats[count++] = db->bookings[i].seat_number;
            }
        }
    }
    return count;
}

void storage_seed_default_data(Database* db) {
    if (!db) return;

    db->user_count = 0;
    db->bus_count = 0;
    db->route_count = 0;
    db->trip_count = 0;
    db->booking_count = 0;
    db->notice_count = 0;

    /* 1. Default Users */
    User u1 = {1, "aryan", "User@123", "Aryan Sharma", "9876543210", ROLE_PASSENGER, CONC_STUDENT};
    db->users[db->user_count++] = u1;

    User u2 = {2, "admin", "Admin@123", "Chief Transport Controller", "011-23864000", ROLE_ADMIN, CONC_NONE};
    db->users[db->user_count++] = u2;

    User u3 = {3, "driver", "Driver@123", "Umesh Kumar (Sr Pilot)", "9812345678", ROLE_DRIVER, CONC_NONE};
    db->users[db->user_count++] = u3;

    User u4 = {4, "conductor", "Conductor@123", "Rajesh Varma (Lead Inspector)", "9876501234", ROLE_CONDUCTOR, CONC_NONE};
    db->users[db->user_count++] = u4;

    User u5 = {5, "sunita", "User@123", "Sunita Devi", "9811223344", ROLE_PASSENGER, CONC_SENIOR};
    db->users[db->user_count++] = u5;

    /* 2. Default Buses */
    Bus b1 = {1, "HR-03-AA-1001", "Haryana Roadways (Govt)", BUS_GOVT_ORDINARY, 40, 1.0, true};
    db->buses[db->bus_count++] = b1;

    Bus b2 = {2, "DL-1P-B-9921", "DTC Intercity Express (Govt)", BUS_GOVT_EXPRESS, 44, 1.20, true};
    db->buses[db->bus_count++] = b2;

    Bus b3 = {3, "UP-16-CD-4040", "UPSRTC Janrath AC (Govt)", BUS_GOVT_EXPRESS, 40, 1.25, true};
    db->buses[db->bus_count++] = b3;

    Bus b4 = {4, "HR-55-V-8800", "Zingbus Electric Luxury EV", BUS_ELECTRIC_EV, 36, 1.50, true};
    db->buses[db->bus_count++] = b4;

    Bus b5 = {5, "DL-01-VL-7777", "IntrCity SmartBus Volvo Sleeper", BUS_VOLVO_LUXURY, 32, 1.75, true};
    db->buses[db->bus_count++] = b5;

    /* 3. Default Routes with Intermediate Stations */
    Route r1;
    memset(&r1, 0, sizeof(Route));
    r1.id = 1;
    strcpy(r1.route_code, "RT-DEL-CHD");
    strcpy(r1.origin, "Delhi ISBT Kashmiri Gate");
    strcpy(r1.destination, "Chandigarh ISBT 43");
    r1.total_distance_km = 250.0;
    r1.num_stops = 5;
    strcpy(r1.stops[0].name, "Delhi ISBT");         r1.stops[0].distance_km = 0.0;   r1.stops[0].eta_minutes = 0;
    strcpy(r1.stops[1].name, "Panipat Toll");        r1.stops[1].distance_km = 85.0;  r1.stops[1].eta_minutes = 90;
    strcpy(r1.stops[2].name, "Karnal Bypass");       r1.stops[2].distance_km = 130.0; r1.stops[2].eta_minutes = 140;
    strcpy(r1.stops[3].name, "Ambala Cantt");        r1.stops[3].distance_km = 200.0; r1.stops[3].eta_minutes = 210;
    strcpy(r1.stops[4].name, "Chandigarh ISBT 43");  r1.stops[4].distance_km = 250.0; r1.stops[4].eta_minutes = 270;
    r1.is_active = true;
    db->routes[db->route_count++] = r1;

    Route r2;
    memset(&r2, 0, sizeof(Route));
    r2.id = 2;
    strcpy(r2.route_code, "RT-DEL-JPR");
    strcpy(r2.origin, "Delhi ISBT Sarai Kale Khan");
    strcpy(r2.destination, "Jaipur Sindhi Camp");
    r2.total_distance_km = 280.0;
    r2.num_stops = 5;
    strcpy(r2.stops[0].name, "Delhi SKK");           r2.stops[0].distance_km = 0.0;   r2.stops[0].eta_minutes = 0;
    strcpy(r2.stops[1].name, "Gurugram IFFCO Chowk");r2.stops[1].distance_km = 35.0;  r2.stops[1].eta_minutes = 45;
    strcpy(r2.stops[2].name, "Neemrana Hub");        r2.stops[2].distance_km = 125.0; r2.stops[2].eta_minutes = 150;
    strcpy(r2.stops[3].name, "Shahpura Station");    r2.stops[3].distance_km = 215.0; r2.stops[3].eta_minutes = 240;
    strcpy(r2.stops[4].name, "Jaipur Sindhi Camp");  r2.stops[4].distance_km = 280.0; r2.stops[4].eta_minutes = 320;
    r2.is_active = true;
    db->routes[db->route_count++] = r2;

    Route r3;
    memset(&r3, 0, sizeof(Route));
    r3.id = 3;
    strcpy(r3.route_code, "RT-DEL-LKO");
    strcpy(r3.origin, "Delhi Anand Vihar ISBT");
    strcpy(r3.destination, "Lucknow Alambagh");
    r3.total_distance_km = 530.0;
    r3.num_stops = 5;
    strcpy(r3.stops[0].name, "Delhi Anand Vihar");   r3.stops[0].distance_km = 0.0;   r3.stops[0].eta_minutes = 0;
    strcpy(r3.stops[1].name, "Noida Expressway");    r3.stops[1].distance_km = 25.0;  r3.stops[1].eta_minutes = 30;
    strcpy(r3.stops[2].name, "Agra Yamuna Toll");    r3.stops[2].distance_km = 210.0; r3.stops[2].eta_minutes = 200;
    strcpy(r3.stops[3].name, "Etawah Depot");        r3.stops[3].distance_km = 330.0; r3.stops[3].eta_minutes = 330;
    strcpy(r3.stops[4].name, "Lucknow Alambagh");    r3.stops[4].distance_km = 530.0; r3.stops[4].eta_minutes = 510;
    r3.is_active = true;
    db->routes[db->route_count++] = r3;

    Route r4;
    memset(&r4, 0, sizeof(Route));
    r4.id = 4;
    strcpy(r4.route_code, "RT-CHD-SML");
    strcpy(r4.origin, "Chandigarh ISBT 43");
    strcpy(r4.destination, "Shimla ISBT Tutikandi");
    r4.total_distance_km = 115.0;
    r4.num_stops = 4;
    strcpy(r4.stops[0].name, "Chandigarh ISBT 43");  r4.stops[0].distance_km = 0.0;   r4.stops[0].eta_minutes = 0;
    strcpy(r4.stops[1].name, "Kalka Pinjore");       r4.stops[1].distance_km = 30.0;  r4.stops[1].eta_minutes = 45;
    strcpy(r4.stops[2].name, "Solan Bypass");        r4.stops[2].distance_km = 70.0;  r4.stops[2].eta_minutes = 110;
    strcpy(r4.stops[3].name, "Shimla Tutikandi");    r4.stops[3].distance_km = 115.0; r4.stops[3].eta_minutes = 190;
    r4.is_active = true;
    db->routes[db->route_count++] = r4;

    /* 4. Default Trips */
    Trip t1 = {1, "TRIP-DEL-CHD-0700", 1, 1, 3, "2026-11-26", "07:00", 280.0, TRIP_SCHEDULED, 0, 0, 78.0, 45};
    db->trips[db->trip_count++] = t1;

    Trip t2 = {2, "TRIP-DEL-CHD-0830", 1, 4, 3, "2026-11-26", "08:30", 450.0, TRIP_SCHEDULED, 0, 0, 88.0, 52};
    db->trips[db->trip_count++] = t2;

    Trip t3 = {3, "TRIP-DEL-CHD-1400", 1, 2, 3, "2026-11-26", "14:00", 310.0, TRIP_SCHEDULED, 0, 0, 42.0, 30};
    db->trips[db->trip_count++] = t3;

    Trip t4 = {4, "TRIP-DEL-CHD-1730", 1, 5, 3, "2026-11-26", "17:30", 650.0, TRIP_SCHEDULED, 0, 0, 93.0, 60};
    db->trips[db->trip_count++] = t4;

    Trip t5 = {5, "TRIP-DEL-JPR-0630", 2, 3, 3, "2026-11-26", "06:30", 360.0, TRIP_SCHEDULED, 0, 0, 62.0, 34};
    db->trips[db->trip_count++] = t5;

    Trip t6 = {6, "TRIP-DEL-JPR-1800", 2, 4, 3, "2026-11-26", "18:00", 520.0, TRIP_SCHEDULED, 0, 0, 85.0, 48};
    db->trips[db->trip_count++] = t6;

    Trip t7 = {7, "TRIP-DEL-LKO-2100", 3, 5, 3, "2026-11-26", "21:00", 950.0, TRIP_SCHEDULED, 0, 0, 90.0, 65};
    db->trips[db->trip_count++] = t7;

    Trip t8 = {8, "TRIP-CHD-SML-0900", 4, 1, 3, "2026-11-26", "09:00", 180.0, TRIP_SCHEDULED, 0, 0, 50.0, 25};
    db->trips[db->trip_count++] = t8;

    /* 5. Pre-seeded Sample Bookings */
    Booking bk1 = {1, "ET-882101", 1, 1, "Aryan Sharma", "9876543210", 4,
                   "Delhi ISBT", "Chandigarh ISBT 43", 280.0, 70.0, 210.0, "STUDENT25",
                   "2026-11-25 14:20", false, false, "TOK-DEL-8821"};
    db->bookings[db->booking_count++] = bk1;

    Booking bk2 = {2, "ET-882102", 1, 5, "Sunita Devi", "9811223344", 7,
                   "Delhi ISBT", "Chandigarh ISBT 43", 280.0, 140.0, 140.0, "SENIOR50",
                   "2026-11-25 14:40", false, false, "TOK-DEL-8822"};
    db->bookings[db->booking_count++] = bk2;

    Booking bk3 = {3, "ET-882103", 1, 0, "Rohan Verma", "9822334455", 12,
                   "Delhi ISBT", "Ambala Cantt", 220.0, 0.0, 220.0, "NONE",
                   "2026-11-25 15:00", false, false, "TOK-DEL-8823"};
    db->bookings[db->booking_count++] = bk3;

    int trip2_seats[] = {1, 2, 5, 8, 9, 10, 14, 15, 18, 19, 21, 22, 25, 26, 29, 30};
    for (int i = 0; i < 16; i++) {
        Booking b;
        memset(&b, 0, sizeof(Booking));
        b.id = db->booking_count + 1;
        snprintf(b.pnr, sizeof(b.pnr), "ET-77%04d", 100 + i);
        b.trip_id = 2;
        b.user_id = 0;
        snprintf(b.passenger_name, sizeof(b.passenger_name), "Commuter %d", i + 1);
        strcpy(b.passenger_phone, "9800000000");
        b.seat_number = trip2_seats[i];
        strcpy(b.from_stop, "Delhi ISBT");
        strcpy(b.to_stop, "Chandigarh ISBT 43");
        b.original_fare = 450.0;
        b.discount_amount = 0.0;
        b.final_fare = 450.0;
        strcpy(b.concession_code, "NONE");
        strcpy(b.booking_time, "2026-11-25 10:00");
        b.is_boarded = false;
        b.is_cancelled = false;
        snprintf(b.verification_token, sizeof(b.verification_token), "TOK-CHD-%04d", 500 + i);
        db->bookings[db->booking_count++] = b;
    }

    /* 6. Official Government Road Notices */
    Notice n1 = {1, "2026-11-25", "MoRTH & Traffic Police",
                 "Dense Winter Fog Advisory on NH-44",
                 "Strict speed limit of 50 km/h enforced between Panipat & Karnal due to low visibility. Buses equipped with dual fog-lamps.",
                 NOTICE_WARNING};
    db->notices[db->notice_count++] = n1;

    Notice n2 = {2, "2026-11-24", "Haryana & Delhi Transport Dept",
                 "Mahila Yatra 30% Concession Pass Active",
                 "Women commuters travelling on all State Roadways Express services are eligible for 30% subsidized fares with voucher MAHILA30.",
                 NOTICE_INFO};
    db->notices[db->notice_count++] = n2;

    Notice n3 = {3, "2026-11-22", "NHAI Highway Authority",
                 "Digital Fastag & Electronic QR Boarding Circular",
                 "All inter-state bus passenger terminals now support instant contactless digital boarding pass verification for paperless travel.",
                 NOTICE_INFO};
    db->notices[db->notice_count++] = n3;

    Notice n4 = {4, "2026-11-20", "Himachal Road Transport (HRTC)",
                 "Hill Route Safety Protocol: Solan-Shimla Corridor",
                 "Night speed restrictions applied on mountainous bends. Passenger manifests verified at Kalka checkpost.",
                 NOTICE_ALERT};
    db->notices[db->notice_count++] = n4;
}

bool storage_save_all(const Database* db) {
    if (!db) return false;
    MAKE_DIR("data");

    /* Save Users */
    FILE* f_users = fopen("data/users.txt", "w");
    if (f_users) {
        fprintf(f_users, "%d\n", db->user_count);
        for (int i = 0; i < db->user_count; i++) {
            const User* u = &db->users[i];
            fprintf(f_users, "%d|%s|%s|%s|%s|%d|%d\n",
                    u->id, u->username, u->password, u->name, u->phone, (int)u->role, (int)u->concession);
        }
        fclose(f_users);
    }

    /* Save Buses */
    FILE* f_buses = fopen("data/buses.txt", "w");
    if (f_buses) {
        fprintf(f_buses, "%d\n", db->bus_count);
        for (int i = 0; i < db->bus_count; i++) {
            const Bus* b = &db->buses[i];
            fprintf(f_buses, "%d|%s|%s|%d|%d|%.2f|%d\n",
                    b->id, b->bus_number, b->operator_name, (int)b->type, b->total_seats, b->fare_multiplier, b->is_active ? 1 : 0);
        }
        fclose(f_buses);
    }

    /* Save Routes */
    FILE* f_routes = fopen("data/routes.txt", "w");
    if (f_routes) {
        fprintf(f_routes, "%d\n", db->route_count);
        for (int i = 0; i < db->route_count; i++) {
            const Route* r = &db->routes[i];
            fprintf(f_routes, "%d|%s|%s|%s|%.2f|%d|%d\n",
                    r->id, r->route_code, r->origin, r->destination, r->total_distance_km, r->num_stops, r->is_active ? 1 : 0);
            for (int s = 0; s < r->num_stops; s++) {
                fprintf(f_routes, "  %s|%.2f|%d\n",
                        r->stops[s].name, r->stops[s].distance_km, r->stops[s].eta_minutes);
            }
        }
        fclose(f_routes);
    }

    /* Save Trips */
    FILE* f_trips = fopen("data/trips.txt", "w");
    if (f_trips) {
        fprintf(f_trips, "%d\n", db->trip_count);
        for (int i = 0; i < db->trip_count; i++) {
            const Trip* t = &db->trips[i];
            fprintf(f_trips, "%d|%s|%d|%d|%d|%s|%s|%.2f|%d|%d|%d|%.2f|%d\n",
                    t->id, t->trip_code, t->route_id, t->bus_id, t->driver_id,
                    t->departure_date, t->departure_time, t->base_fare,
                    (int)t->status, t->current_stop_idx, t->delay_minutes,
                    t->historical_avg_pct, t->sample_count);
        }
        fclose(f_trips);
    }

    /* Save Bookings */
    FILE* f_books = fopen("data/bookings.txt", "w");
    if (f_books) {
        fprintf(f_books, "%d\n", db->booking_count);
        for (int i = 0; i < db->booking_count; i++) {
            const Booking* b = &db->bookings[i];
            fprintf(f_books, "%d|%s|%d|%d|%s|%s|%d|%s|%s|%.2f|%.2f|%.2f|%s|%s|%d|%d|%s\n",
                    b->id, b->pnr, b->trip_id, b->user_id,
                    b->passenger_name, b->passenger_phone, b->seat_number,
                    b->from_stop, b->to_stop,
                    b->original_fare, b->discount_amount, b->final_fare,
                    b->concession_code, b->booking_time,
                    b->is_boarded ? 1 : 0, b->is_cancelled ? 1 : 0,
                    b->verification_token);
        }
        fclose(f_books);
    }

    /* Save Notices */
    FILE* f_notices = fopen("data/notices.txt", "w");
    if (f_notices) {
        fprintf(f_notices, "%d\n", db->notice_count);
        for (int i = 0; i < db->notice_count; i++) {
            const Notice* n = &db->notices[i];
            fprintf(f_notices, "%d|%s|%s|%s|%s|%d\n",
                    n->id, n->date, n->department, n->title, n->message, (int)n->severity);
        }
        fclose(f_notices);
    }

    return true;
}

bool storage_load_all(Database* db) {
    if (!db) return false;
    FILE* f_users = fopen("data/users.txt", "r");
    if (!f_users) return false;

    char line[512];
    if (fgets(line, sizeof(line), f_users)) {
        int count = atoi(line);
        db->user_count = 0;
        for (int i = 0; i < count && i < MAX_USERS; i++) {
            if (fgets(line, sizeof(line), f_users)) {
                User u;
                memset(&u, 0, sizeof(User));
                int role_int = 1, conc_int = 0;
                sscanf(line, "%d|%[^|]|%[^|]|%[^|]|%[^|]|%d|%d",
                       &u.id, u.username, u.password, u.name, u.phone, &role_int, &conc_int);
                u.role = (UserRole)role_int;
                u.concession = (ConcessionType)conc_int;
                db->users[db->user_count++] = u;
            }
        }
    }
    fclose(f_users);

    FILE* f_buses = fopen("data/buses.txt", "r");
    if (f_buses) {
        if (fgets(line, sizeof(line), f_buses)) {
            int count = atoi(line);
            db->bus_count = 0;
            for (int i = 0; i < count && i < MAX_BUSES; i++) {
                if (fgets(line, sizeof(line), f_buses)) {
                    Bus b;
                    memset(&b, 0, sizeof(Bus));
                    int type_int = 1, active_int = 1;
                    sscanf(line, "%d|%[^|]|%[^|]|%d|%d|%lf|%d",
                           &b.id, b.bus_number, b.operator_name, &type_int, &b.total_seats, &b.fare_multiplier, &active_int);
                    b.type = (BusType)type_int;
                    b.is_active = (active_int != 0);
                    db->buses[db->bus_count++] = b;
                }
            }
        }
        fclose(f_buses);
    }

    FILE* f_routes = fopen("data/routes.txt", "r");
    if (f_routes) {
        if (fgets(line, sizeof(line), f_routes)) {
            int count = atoi(line);
            db->route_count = 0;
            for (int i = 0; i < count && i < MAX_ROUTES; i++) {
                if (fgets(line, sizeof(line), f_routes)) {
                    Route r;
                    memset(&r, 0, sizeof(Route));
                    int active_int = 1;
                    sscanf(line, "%d|%[^|]|%[^|]|%[^|]|%lf|%d|%d",
                           &r.id, r.route_code, r.origin, r.destination, &r.total_distance_km, &r.num_stops, &active_int);
                    r.is_active = (active_int != 0);
                    for (int s = 0; s < r.num_stops && s < MAX_STOPS_PER_ROUTE; s++) {
                        if (fgets(line, sizeof(line), f_routes)) {
                            sscanf(line, " %[^|]|%lf|%d",
                                   r.stops[s].name, &r.stops[s].distance_km, &r.stops[s].eta_minutes);
                        }
                    }
                    db->routes[db->route_count++] = r;
                }
            }
        }
        fclose(f_routes);
    }

    FILE* f_trips = fopen("data/trips.txt", "r");
    if (f_trips) {
        if (fgets(line, sizeof(line), f_trips)) {
            int count = atoi(line);
            db->trip_count = 0;
            for (int i = 0; i < count && i < MAX_TRIPS; i++) {
                if (fgets(line, sizeof(line), f_trips)) {
                    Trip t;
                    memset(&t, 0, sizeof(Trip));
                    int status_int = 1;
                    sscanf(line, "%d|%[^|]|%d|%d|%d|%[^|]|%[^|]|%lf|%d|%d|%d|%lf|%d",
                           &t.id, t.trip_code, &t.route_id, &t.bus_id, &t.driver_id,
                           t.departure_date, t.departure_time, &t.base_fare,
                           &status_int, &t.current_stop_idx, &t.delay_minutes,
                           &t.historical_avg_pct, &t.sample_count);
                    t.status = (TripStatus)status_int;
                    db->trips[db->trip_count++] = t;
                }
            }
        }
        fclose(f_trips);
    }

    FILE* f_books = fopen("data/bookings.txt", "r");
    if (f_books) {
        if (fgets(line, sizeof(line), f_books)) {
            int count = atoi(line);
            db->booking_count = 0;
            for (int i = 0; i < count && i < MAX_BOOKINGS; i++) {
                if (fgets(line, sizeof(line), f_books)) {
                    Booking b;
                    memset(&b, 0, sizeof(Booking));
                    int boarded_int = 0, cancelled_int = 0;
                    sscanf(line, "%d|%[^|]|%d|%d|%[^|]|%[^|]|%d|%[^|]|%[^|]|%lf|%lf|%lf|%[^|]|%[^|]|%d|%d|%s",
                           &b.id, b.pnr, &b.trip_id, &b.user_id,
                           b.passenger_name, b.passenger_phone, &b.seat_number,
                           b.from_stop, b.to_stop,
                           &b.original_fare, &b.discount_amount, &b.final_fare,
                           b.concession_code, b.booking_time,
                           &boarded_int, &cancelled_int,
                           b.verification_token);
                    b.is_boarded = (boarded_int != 0);
                    b.is_cancelled = (cancelled_int != 0);
                    db->bookings[db->booking_count++] = b;
                }
            }
        }
        fclose(f_books);
    }

    FILE* f_notices = fopen("data/notices.txt", "r");
    if (f_notices) {
        if (fgets(line, sizeof(line), f_notices)) {
            int count = atoi(line);
            db->notice_count = 0;
            for (int i = 0; i < count && i < MAX_NOTICES; i++) {
                if (fgets(line, sizeof(line), f_notices)) {
                    Notice n;
                    memset(&n, 0, sizeof(Notice));
                    int sev_int = 1;
                    sscanf(line, "%d|%[^|]|%[^|]|%[^|]|%[^|]|%d",
                           &n.id, n.date, n.department, n.title, n.message, &sev_int);
                    n.severity = (NoticeSeverity)sev_int;
                    db->notices[db->notice_count++] = n;
                }
            }
        }
        fclose(f_notices);
    }

    return true;
}

void storage_init(Database* db) {
    if (!db) return;
    memset(db, 0, sizeof(Database));

    if (!storage_load_all(db) || db->user_count == 0 || db->trip_count == 0) {
        storage_seed_default_data(db);
        storage_save_all(db);
    }
}
