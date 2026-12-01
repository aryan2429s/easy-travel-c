#ifndef TRAVEL_PLANNER_H
#define TRAVEL_PLANNER_H

#include "models.h"

int travel_search_trips(const Database* db, const char* origin_query, const char* dest_query,
                        int* out_trip_indices, int max_results);
void travel_sort_by_occupancy(const Database* db, int* trip_indices, int count);
void travel_sort_by_fare(const Database* db, int* trip_indices, int count);
void travel_sort_by_time(const Database* db, int* trip_indices, int count);
void travel_print_itinerary(const Route* route, const Trip* trip);

#endif /* TRAVEL_PLANNER_H */
