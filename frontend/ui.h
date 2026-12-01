#ifndef UI_H
#define UI_H

#include "../backend/models.h"

void ui_init(void);
void ui_clear_screen(void);
void ui_pause(void);
void ui_header(const char* title);
void ui_section(const char* subtitle);
void ui_separator(void);

void ui_draw_seat_map(int total_seats, const int* occupied_seats, int occupied_count, int selected_seat);
void ui_print_ticket(const Booking* booking, const Trip* trip, const Route* route, const Bus* bus);

void ui_get_string(const char* prompt, char* buffer, int max_len);
int ui_get_int(const char* prompt, int min_val, int max_val);
double ui_get_double(const char* prompt, double min_val, double max_val);
bool ui_confirm(const char* prompt);

void ui_print_notices(const Notice* notices, int count);

#endif /* UI_H */
