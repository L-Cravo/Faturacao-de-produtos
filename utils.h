/**
 * Shared utility function declarations.
 * @file utils.h
 * @author ist1117782
 */
#ifndef UTILS_H
#define UTILS_H

#define ERROR -2
#define PRODUCT_NOT_FOUND -1
#define FALSE 0
#define SUCCESS 1
#define TRUE 1

#include "defs.h"

int validate_ean(const char *ean);
int find_product_idx(System *sys, const char *ean);
void sorted_ean_insert(System *sys, int product_idx);
void remove_product(System *sys, int product_idx);
void free_system(System *sys);
long long round_to_cents(double value);
long long calc_price_with_iva(double price, int quantity, int iva_rate);

#endif
