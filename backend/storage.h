#ifndef STORAGE_H
#define STORAGE_H

#include "models.h"

/* Initialize storage and populate database (loads from files or creates default seeds) */
void storage_init(Database* db);

/* Save all database entities to data directory */
bool storage_save_all(const Database* db);

/* Load all entities from disk */
bool storage_load_all(Database* db);

/* Pre-seed realistic public transit routes, buses, trips, users, and road notices */
void storage_seed_default_data(Database* db);

/* Helper finders */
User* db_find_user_by_username(Database* db, const char* username);
User* db_find_user_by_id(Database* db, int id);
Bus* db_find_bus_by_id(Database* db, int id);
Route* db_find_route_by_id(Database* db, int id);
Trip* db_find_trip_by_id(Database* db, int id);
Booking* db_find_booking_by_pnr(Database* db, const char* pnr);
Booking* db_find_booking_by_token(Database* db, const char* token);

/* Count active bookings for a trip */
int db_count_trip_bookings(const Database* db, int trip_id);

/* Check if a specific seat is booked on a trip */
bool db_is_seat_booked(const Database* db, int trip_id, int seat_no);

/* Get list of occupied seats */
int db_get_occupied_seats(const Database* db, int trip_id, int* out_seats, int max_seats);

#endif /* STORAGE_H */
