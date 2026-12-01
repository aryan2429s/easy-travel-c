#include "crowd_engine.h"
#include "storage.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

const char* crowd_level_to_label(CrowdLevel level) {
    switch (level) {
        case CROWD_LOW:    return "LOW (Comfortable)";
        case CROWD_MEDIUM: return "MEDIUM (Moderate)";
        case CROWD_HIGH:   return "HIGH (Crowded)";
        case CROWD_FULL:   return "FULL (Standing Only / Sold Out)";
        default:           return "UNKNOWN";
    }
}

double crowd_calculate_peak_multiplier(const char* time_str, int day_of_week) {
    if (!time_str || strlen(time_str) < 4) return 1.0;

    int hour = 0, minute = 0;
    if (sscanf(time_str, "%d:%d", &hour, &minute) < 1) {
        return 1.0;
    }
    double total_minutes = hour * 60.0 + minute;
    double multiplier = 1.0;

    /* Morning Peak: 07:30 to 09:45 (450 to 585 mins) */
    if (total_minutes >= 450 && total_minutes <= 585) {
        multiplier = 1.35;
    }
    /* Early Morning shift: 06:00 to 07:30 (360 to 450 mins) */
    else if (total_minutes >= 360 && total_minutes < 450) {
        multiplier = 1.15;
    }
    /* Evening Office Return Peak: 16:30 to 19:45 (990 to 1185 mins) */
    else if (total_minutes >= 990 && total_minutes <= 1185) {
        multiplier = 1.38;
    }
    /* Afternoon College/School Shift: 12:30 to 14:15 (750 to 855 mins) */
    else if (total_minutes >= 750 && total_minutes <= 855) {
        multiplier = 1.10;
    }
    /* Late Night: after 21:00 or before 06:00 */
    else if (total_minutes >= 1260 || total_minutes < 360) {
        multiplier = 0.65;
    }
    else {
        multiplier = 0.90; /* Off-peak mid-day */
    }

    /* Day of week adjustments (0 = Sunday, 6 = Saturday) */
    if (day_of_week == 0) {
        multiplier *= 0.80; /* Sunday reduction */
    } else if (day_of_week == 6) {
        multiplier *= 0.92; /* Saturday slight reduction */
    } else if (day_of_week == 1 || day_of_week == 5) {
        multiplier *= 1.08; /* Monday morning rush & Friday evening rush */
    }

    return multiplier;
}

CrowdPrediction crowd_predict_trip(const Database* db, const Trip* trip) {
    CrowdPrediction pred;
    memset(&pred, 0, sizeof(CrowdPrediction));

    if (!db || !trip) {
        strcpy(pred.crowd_label, "UNKNOWN");
        strcpy(pred.recommendation, "No trip details provided.");
        return pred;
    }

    Bus* bus = db_find_bus_by_id((Database*)db, trip->bus_id);
    int total_seats = (bus && bus->total_seats > 0) ? bus->total_seats : 40;
    int booked_seats = db_count_trip_bookings(db, trip->id);

    pred.total_seats = total_seats;
    pred.current_booked_seats = booked_seats;

    double current_occupancy_pct = ((double)booked_seats / (double)total_seats) * 100.0;

    int day_of_week = 2;
    int y, m, d;
    if (sscanf(trip->departure_date, "%d-%d-%d", &y, &m, &d) == 3) {
        struct tm timeinfo;
        memset(&timeinfo, 0, sizeof(timeinfo));
        timeinfo.tm_year = y - 1900;
        timeinfo.tm_mon = m - 1;
        timeinfo.tm_mday = d;
        mktime(&timeinfo);
        day_of_week = timeinfo.tm_wday;
    }

    double peak_mult = crowd_calculate_peak_multiplier(trip->departure_time, day_of_week);
    pred.peak_multiplier = peak_mult;

    double prior_default = 50.0;
    int samples = trip->sample_count > 0 ? trip->sample_count : 15;
    double hist_avg = trip->historical_avg_pct > 0 ? trip->historical_avg_pct : 50.0;
    double smoothed_hist = (samples * hist_avg + 10.0 * prior_default) / (samples + 10.0);

    double expected_demand = smoothed_hist * peak_mult;
    if (expected_demand > 100.0) expected_demand = 100.0;
    if (expected_demand < 5.0) expected_demand = 5.0;

    double hist_weight = 0.50;
    double actual_weight = 0.50;
    double predicted_pct = (expected_demand * hist_weight) + (current_occupancy_pct * actual_weight);

    /* Mathematical Invariant: Predicted occupancy can NEVER be lower than actual confirmed seats */
    if (predicted_pct < current_occupancy_pct) {
        predicted_pct = current_occupancy_pct;
    }

    /* Peak hour walk-in allowance if seats remain */
    if (peak_mult >= 1.25 && (100.0 - predicted_pct) > 10.0) {
        predicted_pct += (100.0 - predicted_pct) * 0.20;
    }

    if (predicted_pct > 100.0) predicted_pct = 100.0;
    if (predicted_pct < 0.0) predicted_pct = 0.0;

    pred.predicted_occupancy_pct = round(predicted_pct * 10.0) / 10.0;
    pred.confidence_score = 0.85 + (samples >= 30 ? 0.10 : 0.04);
    if (pred.confidence_score > 0.98) pred.confidence_score = 0.98;

    int predicted_seats_occupied = (int)round((pred.predicted_occupancy_pct / 100.0) * total_seats);
    if (predicted_seats_occupied < booked_seats) predicted_seats_occupied = booked_seats;
    pred.estimated_seats_available = total_seats - predicted_seats_occupied;
    if (pred.estimated_seats_available < 0) pred.estimated_seats_available = 0;

    if (pred.predicted_occupancy_pct < 40.0) {
        pred.crowd_level = CROWD_LOW;
        strcpy(pred.crowd_label, "LOW");
        pred.comfort_stars = 5;
        snprintf(pred.recommendation, sizeof(pred.recommendation),
                 "Very comfortable journey! Multiple window & aisle seats vacant. Ideal for peaceful travel.");
    } else if (pred.predicted_occupancy_pct <= 75.0) {
        pred.crowd_level = CROWD_MEDIUM;
        strcpy(pred.crowd_label, "MEDIUM");
        pred.comfort_stars = 4;
        snprintf(pred.recommendation, sizeof(pred.recommendation),
                 "Moderate commuter traffic. Good availability, recommend reserving your preferred seat soon.");
    } else if (pred.predicted_occupancy_pct <= 94.0) {
        pred.crowd_level = CROWD_HIGH;
        strcpy(pred.crowd_label, "HIGH");
        pred.comfort_stars = 2;
        snprintf(pred.recommendation, sizeof(pred.recommendation),
                 "High demand expected (peak rush). High occupancy forecasted; book now to avoid missing your seat.");
    } else {
        pred.crowd_level = CROWD_FULL;
        strcpy(pred.crowd_label, "FULL");
        pred.comfort_stars = 1;
        snprintf(pred.recommendation, sizeof(pred.recommendation),
                 "Bus is at near 100%% capacity! Standing room only or sold out. Consider taking the next scheduled departure.");
    }

    return pred;
}

void crowd_print_card(const CrowdPrediction* pred, const Bus* bus) {
    if (!pred) return;

    printf("\n  +----------------- C-ENGINE CROWD FORECAST -----------------+\n");
    printf("  | Forecasted Occupancy:  %5.1f%%   [", pred->predicted_occupancy_pct);

    int filled = (int)(pred->predicted_occupancy_pct / 5.0);
    for (int i = 0; i < 20; i++) {
        if (i < filled) printf("#");
        else printf(".");
    }
    printf("]   |\n");

    printf("  | Crowd Level:           %-16s (Peak Factor: %.2fx) |\n", pred->crowd_label, pred->peak_multiplier);

    printf("  | Comfort Rating:        ");
    for (int i = 0; i < 5; i++) {
        if (i < pred->comfort_stars) printf("* ");
        else printf("- ");
    }
    printf("  (Confidence: %2.0f%%)       |\n", pred->confidence_score * 100.0);

    printf("  | Booked Seats:          %2d / %-2d   (Est. Free: %2d)             |\n",
           pred->current_booked_seats, pred->total_seats, pred->estimated_seats_available);

    if (bus) {
        printf("  | Fleet Category:        %-34s |\n", bus_type_to_string(bus->type));
    }
    printf("  +-----------------------------------------------------------+\n");
    printf("  Commuter Guidance: %s\n", pred->recommendation);
}
