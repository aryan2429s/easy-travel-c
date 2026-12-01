#include "travel_planner.h"
#include "crowd_engine.h"
#include "storage.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

static bool str_contains_nocase(const char* haystack, const char* needle) {
    if (!needle || strlen(needle) == 0) return true;
    if (!haystack) return false;

    char h_lower[128], n_lower[128];
    strncpy(h_lower, haystack, sizeof(h_lower) - 1);
    h_lower[sizeof(h_lower) - 1] = '\0';
    strncpy(n_lower, needle, sizeof(n_lower) - 1);
    n_lower[sizeof(n_lower) - 1] = '\0';

    for (int i = 0; h_lower[i]; i++) h_lower[i] = (char)tolower((unsigned char)h_lower[i]);
    for (int i = 0; n_lower[i]; i++) n_lower[i] = (char)tolower((unsigned char)n_lower[i]);

    return strstr(h_lower, n_lower) != NULL;
}

int travel_search_trips(const Database* db, const char* origin_query, const char* dest_query,
                        int* out_trip_indices, int max_results) {
    if (!db || !out_trip_indices || max_results <= 0) return 0;

    int match_count = 0;
    for (int i = 0; i < db->trip_count && match_count < max_results; i++) {
        const Trip* t = &db->trips[i];
        if (t->status == TRIP_CANCELLED || t->status == TRIP_COMPLETED) continue;

        Route* r = db_find_route_by_id((Database*)db, t->route_id);
        if (!r || !r->is_active) continue;

        bool origin_match = false;
        bool dest_match = false;

        if (str_contains_nocase(r->origin, origin_query)) origin_match = true;
        if (str_contains_nocase(r->destination, dest_query)) dest_match = true;

        for (int s = 0; s < r->num_stops; s++) {
            if (str_contains_nocase(r->stops[s].name, origin_query)) origin_match = true;
            if (str_contains_nocase(r->stops[s].name, dest_query)) dest_match = true;
        }

        if (origin_match && dest_match) {
            out_trip_indices[match_count++] = i;
        }
    }

    return match_count;
}

void travel_sort_by_occupancy(const Database* db, int* trip_indices, int count) {
    if (!db || !trip_indices || count <= 1) return;

    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            const Trip* t1 = &db->trips[trip_indices[j]];
            const Trip* t2 = &db->trips[trip_indices[j + 1]];
            CrowdPrediction p1 = crowd_predict_trip(db, t1);
            CrowdPrediction p2 = crowd_predict_trip(db, t2);

            if (p1.predicted_occupancy_pct > p2.predicted_occupancy_pct) {
                int temp = trip_indices[j];
                trip_indices[j] = trip_indices[j + 1];
                trip_indices[j + 1] = temp;
            }
        }
    }
}

void travel_sort_by_fare(const Database* db, int* trip_indices, int count) {
    if (!db || !trip_indices || count <= 1) return;

    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            const Trip* t1 = &db->trips[trip_indices[j]];
            const Trip* t2 = &db->trips[trip_indices[j + 1]];

            Bus* b1 = db_find_bus_by_id((Database*)db, t1->bus_id);
            Bus* b2 = db_find_bus_by_id((Database*)db, t2->bus_id);

            double fare1 = t1->base_fare * (b1 ? b1->fare_multiplier : 1.0);
            double fare2 = t2->base_fare * (b2 ? b2->fare_multiplier : 1.0);

            if (fare1 > fare2) {
                int temp = trip_indices[j];
                trip_indices[j] = trip_indices[j + 1];
                trip_indices[j + 1] = temp;
            }
        }
    }
}

void travel_sort_by_time(const Database* db, int* trip_indices, int count) {
    if (!db || !trip_indices || count <= 1) return;

    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            const Trip* t1 = &db->trips[trip_indices[j]];
            const Trip* t2 = &db->trips[trip_indices[j + 1]];

            if (strcmp(t1->departure_time, t2->departure_time) > 0) {
                int temp = trip_indices[j];
                trip_indices[j] = trip_indices[j + 1];
                trip_indices[j + 1] = temp;
            }
        }
    }
}

void travel_print_itinerary(const Route* route, const Trip* trip) {
    if (!route) return;

    printf("\n  ================ INTERMEDIATE STATION ITINERARY ================\n");
    printf("  Route: %s (%s -> %s)\n", route->route_code, route->origin, route->destination);
    printf("  Total Highway Distance: %.1f km\n", route->total_distance_km);
    if (trip) {
        printf("  Scheduled Departure:    %s at %s  (Status: %s)\n",
               trip->departure_date, trip->departure_time, trip_status_to_string(trip->status));
    }
    printf("  ----------------------------------------------------------------\n");
    printf("  %-4s | %-28s | %-12s | %s\n", "STOP", "STATION / DEPOT", "DISTANCE", "EST. TIMING");
    printf("  -----+------------------------------+--------------+------------\n");

    for (int i = 0; i < route->num_stops; i++) {
        const Stop* s = &route->stops[i];
        char time_str[32];
        if (trip && s->eta_minutes > 0) {
            int d_h = 0, d_m = 0;
            sscanf(trip->departure_time, "%d:%d", &d_h, &d_m);
            int total_m = d_h * 60 + d_m + s->eta_minutes;
            int arr_h = (total_m / 60) % 24;
            int arr_m = total_m % 60;
            snprintf(time_str, sizeof(time_str), "+%d min (%02d:%02d)", s->eta_minutes, arr_h, arr_m);
        } else {
            strcpy(time_str, "Origin (00:00)");
        }

        const char* current_marker = " ";
        if (trip && trip->current_stop_idx == i) {
            current_marker = ">";
        }

        printf("  %s#%02d | %-28s | %5.1f km    | %s\n",
               current_marker, i + 1, s->name, s->distance_km, time_str);
    }
    printf("  ================================================================\n\n");
}
