/**
 * Shopping cart function declarations.
 * @file cart.h
 * @author ist1117782
 */
#ifndef CART_H
#define CART_H

#include "defs.h"

int cart_find(System *sys, int product_idx);
int cart_insert(System *sys, int product_idx, int quantity);
void print_cart(System *sys);
int validate_input(System *sys, char *ean, int quantity);
void cmd_a(System *sys, char *input);

#endif
