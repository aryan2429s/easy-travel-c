#ifndef CONCESSION_H
#define CONCESSION_H

#include "models.h"

typedef struct {
    char code[16];
    char name[64];
    double discount_pct;
    char eligibility[128];
    ConcessionType type;
} ConcessionVoucher;

bool concession_validate_voucher(const char* code, ConcessionVoucher* out_voucher);
double concession_calculate_fare(double base_fare, double bus_multiplier, const char* voucher_code,
                                 double* out_original_fare, double* out_discount_amount);
void concession_display_catalog(void);

#endif /* CONCESSION_H */
