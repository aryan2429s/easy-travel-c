#ifndef MODELS_H
#define MODELS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <math.h>

#define MAX_NAME_LEN 64
#define MAX_CODE_LEN 32
#define MAX_TEXT_LEN 256
#define MAX_STOPS_PER_ROUTE 12
#define MAX_SEATS_PER_BUS 60

#define MAX_USERS 100
#define MAX_BUSES 50
#define MAX_ROUTES 30
#define MAX_TRIPS 100
#define MAX_BOOKINGS 500
#define MAX_NOTICES 50

/* User Roles */
typedef enum {
    ROLE_PASSENGER = 1,
    ROLE_DRIVER = 2,
    ROLE_CONDUCTOR = 3,
    ROLE_ADMIN = 4
} UserRole;

/* Concession Categories */
typedef enum {
    CONC_NONE = 0,
    CONC_SENIOR = 1,   /* 50% Senior Citizen (Age 60+) */
    CONC_WOMEN = 2,    /* 30% Mahila Yatra Subsidy */
    CONC_STUDENT = 3,  /* 25% Student Educational Pass */
    CONC_DEFENCE = 4,  /* 40% Armed Forces / Veterans */
    CONC_WINTER = 5    /* 15% Seasonal Easy Winter Promo */
} ConcessionType;

/* Bus Categories */
typedef enum {
    BUS_GOVT_ORDINARY = 1, /* Haryana / UPSRTC Ordinary Roadways */
    BUS_GOVT_EXPRESS = 2,  /* State Express / Janrath AC */
    BUS_VOLVO_LUXURY = 3,  /* Multi-Axle Volvo AC Sleeper */
    BUS_ELECTRIC_EV = 4    /* NueGo / Zingbus Green EV */
} BusType;

/* Trip Execution Status */
typedef enum {
    TRIP_SCHEDULED = 1,
    TRIP_BOARDING = 2,
    TRIP_IN_TRANSIT = 3,
    TRIP_COMPLETED = 4,
    TRIP_CANCELLED = 5
} TripStatus;

/* Crowd Levels */
typedef enum {
    CROWD_LOW = 1,      /* Occupancy < 40% */
    CROWD_MEDIUM = 2,   /* Occupancy 40% - 75% */
    CROWD_HIGH = 3,     /* Occupancy 76% - 94% */
    CROWD_FULL = 4      /* Occupancy >= 95% */
} CrowdLevel;

/* Notice Alert Severity */
typedef enum {
    NOTICE_INFO = 1,
    NOTICE_WARNING = 2,
    NOTICE_ALERT = 3
} NoticeSeverity;

/* Entities */

typedef struct {
    int id;
    char username[32];
    char password[32];
    char name[MAX_NAME_LEN];
    char phone[16];
    UserRole role;
    ConcessionType concession;
} User;

typedef struct {
    int id;
    char bus_number[MAX_CODE_LEN];    /* e.g. "HR-03-AA-1001" */
    char operator_name[MAX_NAME_LEN]; /* e.g. "Haryana Roadways (Govt)" */
    BusType type;
    int total_seats;
    double fare_multiplier;           /* 1.0 = standard, 1.7 = luxury */
    bool is_active;
} Bus;

typedef struct {
    char name[MAX_NAME_LEN];
    double distance_km;               /* Distance from origin */
    int eta_minutes;                  /* Estimated arrival minutes from departure */
} Stop;

typedef struct {
    int id;
    char route_code[16];              /* e.g. "RT-DEL-CHD" */
    char origin[MAX_NAME_LEN];
    char destination[MAX_NAME_LEN];
    double total_distance_km;
    int num_stops;
    Stop stops[MAX_STOPS_PER_ROUTE];
    bool is_active;
} Route;

typedef struct {
    int id;
    char trip_code[24];               /* e.g. "TRIP-201" */
    int route_id;
    int bus_id;
    int driver_id;
    char departure_date[16];          /* "YYYY-MM-DD" */
    char departure_time[8];           /* "HH:MM" e.g. "07:30" */
    double base_fare;
    TripStatus status;
    int current_stop_idx;             /* 0 = origin, up to num_stops-1 */
    int delay_minutes;
    double historical_avg_pct;        /* e.g. 70.0% */
    int sample_count;                 /* historical trip count */
} Trip;

typedef struct {
    int id;
    char pnr[16];                     /* e.g. "ET-783921" */
    int trip_id;
    int user_id;
    char passenger_name[MAX_NAME_LEN];
    char passenger_phone[16];
    int seat_number;                  /* 1 to total_seats */
    char from_stop[MAX_NAME_LEN];
    char to_stop[MAX_NAME_LEN];
    double original_fare;
    double discount_amount;
    double final_fare;
    char concession_code[16];
    char booking_time[24];            /* "YYYY-MM-DD HH:MM" */
    bool is_boarded;
    bool is_cancelled;
    char verification_token[32];      /* Unique hash-like ticket security token */
} Booking;

typedef struct {
    int id;
    char date[16];
    char department[MAX_NAME_LEN];   /* e.g. "Ministry of Road Transport (MoRTH)" */
    char title[MAX_NAME_LEN];
    char message[MAX_TEXT_LEN];
    NoticeSeverity severity;
} Notice;

/* Prediction & Analytics Result Struct */
typedef struct {
    double predicted_occupancy_pct;
    CrowdLevel crowd_level;
    char crowd_label[16];
    int comfort_stars;                /* 1 to 5 stars */
    double confidence_score;          /* 0.0 to 1.0 */
    double peak_multiplier;           /* e.g. 1.35 */
    int current_booked_seats;
    int total_seats;
    int estimated_seats_available;
    char recommendation[MAX_TEXT_LEN];
} CrowdPrediction;

/* Global In-Memory Database Registry */
typedef struct {
    User users[MAX_USERS];
    int user_count;

    Bus buses[MAX_BUSES];
    int bus_count;

    Route routes[MAX_ROUTES];
    int route_count;

    Trip trips[MAX_TRIPS];
    int trip_count;

    Booking bookings[MAX_BOOKINGS];
    int booking_count;

    Notice notices[MAX_NOTICES];
    int notice_count;

    /* Current logged-in user context */
    User* current_user;
} Database;

/* Helper prototypes */
const char* bus_type_to_string(BusType type);
const char* trip_status_to_string(TripStatus status);
const char* role_to_string(UserRole role);
const char* concession_to_string(ConcessionType conc);
const char* severity_to_string(NoticeSeverity sev);

#endif /* MODELS_H */
