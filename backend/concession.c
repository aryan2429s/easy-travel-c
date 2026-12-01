#include "concession.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

static const ConcessionVoucher ACTIVE_VOUCHERS[] = {
    {"SENIOR50",   "Senior Citizen Welfare Scheme",  50.0, "Age 60+ (Govt Photo ID verification)",        CONC_SENIOR},
    {"MAHILA30",   "State Mahila Yatra Subsidy",     30.0, "Female passengers across State Roadways",     CONC_WOMEN},
    {"STUDENT25",  "Student Educational Pass",        25.0, "Enrolled school/college students with ID",     CONC_STUDENT},
    {"DEFENCE40",  "Armed Forces & Veterans Care",   40.0, "Indian Army, Navy, Air Force & Paramilitary", CONC_DEFENCE},
    {"EASYWINTER", "Winter Travel Promotion Pass",    15.0, "Open to all commuters for winter routes",     CONC_WINTER}
};

static const int VOUCHER_COUNT = sizeof(ACTIVE_VOUCHERS) / sizeof(ACTIVE_VOUCHERS[0]);

bool concession_validate_voucher(const char* code, ConcessionVoucher* out_voucher) {
    if (!code || strlen(code) == 0) return false;

    char upper_code[32];
    strncpy(upper_code, code, sizeof(upper_code) - 1);
    upper_code[sizeof(upper_code) - 1] = '\0';
    for (int i = 0; upper_code[i]; i++) {
        upper_code[i] = (char)toupper((unsigned char)upper_code[i]);
    }

    for (int i = 0; i < VOUCHER_COUNT; i++) {
        if (strcmp(ACTIVE_VOUCHERS[i].code, upper_code) == 0) {
            if (out_voucher) {
                *out_voucher = ACTIVE_VOUCHERS[i];
            }
            return true;
        }
    }
    return false;
}

double concession_calculate_fare(double base_fare, double bus_multiplier, const char* voucher_code,
                                 double* out_original_fare, double* out_discount_amount) {
    double original = base_fare * (bus_multiplier > 0.0 ? bus_multiplier : 1.0);
    double discount = 0.0;

    ConcessionVoucher v;
    if (voucher_code && concession_validate_voucher(voucher_code, &v)) {
        discount = (original * v.discount_pct) / 100.0;
    }

    double final_fare = original - discount;
    if (final_fare < 10.0) final_fare = 10.0;

    if (out_original_fare) *out_original_fare = round(original);
    if (out_discount_amount) *out_discount_amount = round(discount);

    return round(final_fare);
}

void concession_display_catalog(void) {
    printf("\n  ========================================================================\n");
    printf("          OFFICIAL GOVERNMENT TRANSIT CONCESSIONS & VOUCHERS              \n");
    printf("  ========================================================================\n");
    printf("  %-12s | %-4s | %-28s | %s\n", "VOUCHER CODE", "OFF", "SCHEME NAME", "ELIGIBILITY CRITERIA");
    printf("  -------------+------+------------------------------+--------------------\n");
    for (int i = 0; i < VOUCHER_COUNT; i++) {
        printf("  %-12s | %2.0f%%  | %-28s | %s\n",
               ACTIVE_VOUCHERS[i].code,
               ACTIVE_VOUCHERS[i].discount_pct,
               ACTIVE_VOUCHERS[i].name,
               ACTIVE_VOUCHERS[i].eligibility);
    }
    printf("  ========================================================================\n");
    printf("  Tip: Enter voucher code during booking checkout to receive instant discount!\n\n");
}
