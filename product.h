/**
 * Product management function declarations.
 * @file product.h
 * @author ist1117782
 */
#ifndef PRODUCT_H
#define PRODUCT_H

#include "defs.h"

int validate_cmd_p_parameters(System *sys, char *input, char *ean,
                              char iva, double price, char *desc,
                              int quantity, int read_items);
int validate_product(System *sys, char *ean, double price);
int match_wildcard(const char *pattern, const char *text);
void cmd_p(System *sys, char *input);
void cmd_l(System *sys, char *input);

#endif
