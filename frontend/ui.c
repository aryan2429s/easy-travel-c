#include "ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

void ui_init(void) {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD dwMode = 0;
        if (GetConsoleMode(hOut, &dwMode)) {
            dwMode |= 0x0004; /* ENABLE_VIRTUAL_TERMINAL_PROCESSING */
            SetConsoleMode(hOut, dwMode);
        }
    }
#endif
}

void ui_clear_screen(void) {
#ifdef _WIN32
    system("cls");
#else
    printf("\033[H\033[J");
#endif
}

void ui_pause(void) {
    printf("\n  Press [ENTER] to continue...");
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

void ui_separator(void) {
    printf("  ------------------------------------------------------------------------\n");
}

void ui_header(const char* title) {
    printf("\n");
    printf("  ========================================================================\n");
    printf("     EASY TRAVEL: SMART BUS RESERVATION & CROWD PREDICTION SYSTEM        \n");
    printf("  ========================================================================\n");
    if (title && strlen(title) > 0) {
        printf("  >> %s\n", title);
        ui_separator();
    }
}

void ui_section(const char* subtitle) {
    printf("\n  [+] %s\n", subtitle);
    printf("  ........................................................................\n");
}

void ui_get_string(const char* prompt, char* buffer, int max_len) {
    if (!buffer || max_len <= 0) return;
    printf("  %s: ", prompt);
    if (fgets(buffer, max_len, stdin)) {
        size_t len = strlen(buffer);
        if (len > 0 && (buffer[len - 1] == '\n' || buffer[len - 1] == '\r')) {
            buffer[len - 1] = '\0';
        }
        len = strlen(buffer);
        if (len > 0 && (buffer[len - 1] == '\r')) {
            buffer[len - 1] = '\0';
        }
    } else {
        buffer[0] = '\0';
    }
}

int ui_get_int(const char* prompt, int min_val, int max_val) {
    char buf[64];
    int val = 0;
    while (1) {
        printf("  %s (%d - %d): ", prompt, min_val, max_val);
        if (fgets(buf, sizeof(buf), stdin)) {
            if (sscanf(buf, "%d", &val) == 1) {
                if (val >= min_val && val <= max_val) {
                    return val;
                }
            }
        }
        printf("  [!] Please enter a valid number between %d and %d.\n", min_val, max_val);
    }
}

double ui_get_double(const char* prompt, double min_val, double max_val) {
    char buf[64];
    double val = 0.0;
    while (1) {
        printf("  %s (%.1f - %.1f): ", prompt, min_val, max_val);
        if (fgets(buf, sizeof(buf), stdin)) {
            if (sscanf(buf, "%lf", &val) == 1) {
                if (val >= min_val && val <= max_val) {
                    return val;
                }
            }
        }
        printf("  [!] Please enter a valid number between %.1f and %.1f.\n", min_val, max_val);
    }
}

bool ui_confirm(const char* prompt) {
    char buf[16];
    printf("  %s (y/n): ", prompt);
    if (fgets(buf, sizeof(buf), stdin)) {
        if (buf[0] == 'y' || buf[0] == 'Y') return true;
    }
    return false;
}

void ui_draw_seat_map(int total_seats, const int* occupied_seats, int occupied_count, int selected_seat) {
    printf("\n");
    printf("  ====================== BUS SEAT LAYOUT ======================\n");
    printf("  +-----------------------------------------------------------+\n");
    printf("  |                  FRONT (Driver Cabin [D])                 |\n");
    printf("  +-----------------------------------------------------------+\n");

    int rows = (total_seats + 3) / 4;
    for (int r = 0; r < rows; r++) {
        int s1 = r * 4 + 1;
        int s2 = r * 4 + 2;
        int s3 = r * 4 + 3;
        int s4 = r * 4 + 4;

        char b1[16], b2[16], b3[16], b4[16];

        #define FORMAT_SEAT(s, b) \
            if ((s) > total_seats) { \
                strcpy(b, "    "); \
            } else { \
                bool occ = false; \
                for (int _i = 0; _i < occupied_count; _i++) { \
                    if (occupied_seats[_i] == (s)) { occ = true; break; } \
                } \
                if (occ) { \
                    snprintf(b, sizeof(b), "[XX]"); \
                } else if ((s) == selected_seat) { \
                    snprintf(b, sizeof(b), "[**]"); \
                } else { \
                    snprintf(b, sizeof(b), "[%02d]", (s)); \
                } \
            }

        FORMAT_SEAT(s1, b1);
        FORMAT_SEAT(s2, b2);
        FORMAT_SEAT(s3, b3);
        FORMAT_SEAT(s4, b4);

        printf("  |  Row %02d:   %s  %s    |  AISLE  |    %s  %s        |\n",
               r + 1, b1, b2, b3, b4);
    }

    printf("  +-----------------------------------------------------------+\n");
    printf("  |                  REAR (Emergency Exit [E])                |\n");
    printf("  +-----------------------------------------------------------+\n");
    printf("  LEGEND:  [01] = Available    [XX] = Occupied/Booked    [**] = Selected\n\n");
}

void ui_print_ticket(const Booking* booking, const Trip* trip, const Route* route, const Bus* bus) {
    if (!booking || !trip || !route) return;

    printf("\n");
    printf("  +=======================================================================+\n");
    printf("  |            EASY TRAVEL - OFFICIAL DIGITAL BOARDING PASS               |\n");
    printf("  |         Inter-State Roadways Transport Corporation Network            |\n");
    printf("  +=======================================================================+\n");
    printf("  | PNR NUMBER:        %-18s  STATUS: %-19s |\n",
           booking->pnr, booking->is_cancelled ? "CANCELLED" : (booking->is_boarded ? "BOARDED" : "CONFIRMED"));
    printf("  | PASSENGER NAME:    %-18s  PHONE:  %-19s |\n",
           booking->passenger_name, booking->passenger_phone);
    printf("  | SEAT NUMBER:       SEAT #%-13d  DATE:   %-19s |\n",
           booking->seat_number, trip->departure_date);
    printf("  | DEPARTURE TIME:    %-18s  TRIP:   %-19s |\n",
           trip->departure_time, trip->trip_code);
    printf("  +-----------------------------------------------------------------------+\n");
    printf("  | ROUTE:             %-50s |\n", route->route_code);
    printf("  | BOARDING FROM:     %-50s |\n", booking->from_stop);
    printf("  | DESTINATION:       %-50s |\n", booking->to_stop);
    if (bus) {
        printf("  | BUS NUMBER:        %-18s  FLEET:  %-19s |\n",
               bus->bus_number, bus->operator_name);
        printf("  | FLEET CATEGORY:    %-50s |\n", bus_type_to_string(bus->type));
    }
    printf("  +-----------------------------------------------------------------------+\n");
    printf("  | Base Ticket Fare:                 Rs. %6.2f                          |\n", booking->original_fare);
    printf("  | Concession Applied (%-10s):      -Rs. %6.2f                          |\n",
           booking->concession_code, booking->discount_amount);
    printf("  | TOTAL FARE PAID:                  Rs. %6.2f (All Taxes Included)     |\n", booking->final_fare);
    printf("  +-----------------------------------------------------------------------+\n");
    printf("  | DIGITAL VERIFICATION BARCODE / SECURITY HASH:                         |\n");
    printf("  |   ||| | ||||| || |||| ||| ||||| |||| || ||||| | |||| ||               |\n");
    printf("  |   TOKEN: %-58s |\n", booking->verification_token);
    printf("  |   BOOKED AT: %-54s |\n", booking->booking_time);
    printf("  +=======================================================================+\n");
    printf("  * Notice: Please report at boarding platform 15 minutes prior to departure.\n");
    printf("  * Show this digital pass with original Government Photo ID to Conductor.\n\n");
}

void ui_print_notices(const Notice* notices, int count) {
    printf("\n  ========================================================================\n");
    printf("             OFFICIAL GOVERNMENT ROAD ADVISORIES & BULLETINS              \n");
    printf("  ========================================================================\n");
    if (count == 0) {
        printf("  No active notices or highway warnings at this time.\n");
        return;
    }
    for (int i = 0; i < count; i++) {
        const char* sev_tag = "[INFO]";
        if (notices[i].severity == NOTICE_WARNING) sev_tag = "[WARNING]";
        else if (notices[i].severity == NOTICE_ALERT) sev_tag = "[ALERT]";

        printf("  %s %-12s | %s\n", sev_tag, notices[i].date, notices[i].title);
        printf("  Department: %s\n", notices[i].department);
        printf("  Bulletin:   %s\n", notices[i].message);
        printf("  ------------------------------------------------------------------------\n");
    }
}
