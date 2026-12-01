#ifndef CROWD_ENGINE_H
#define CROWD_ENGINE_H

#include "models.h"

CrowdPrediction crowd_predict_trip(const Database* db, const Trip* trip);
double crowd_calculate_peak_multiplier(const char* time_str, int day_of_week);
const char* crowd_level_to_label(CrowdLevel level);
void crowd_print_card(const CrowdPrediction* pred, const Bus* bus);

#endif /* CROWD_ENGINE_H */
