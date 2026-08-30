/**
 * Shared utility functions: EAN validation, binary search, rounding.
 * @file utils.c
 * @author ist1117782
 */
#include "utils.h"
#include "hashtable.h"
#include "invoice.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * Validates an EAN-8 or EAN-13 check digit.
 * @param ean the EAN string to validate
 * @return SUCCESS if valid, ERROR otherwise
 */
int validate_ean(const char *ean) {
	int sum = 0, i, verification_digit, weight;

	size_t len = strlen(ean);

	if (len != 8 && len != 13)
		return ERROR;

	weight = (len == 13) ? 3 : 1;

	for (i = len - 2; i >= 0; i--) {
		sum += (ean[i] - '0') * weight;
		weight = (weight == 3) ? 1 : 3;
	}

	verification_digit = (10 - (sum % 10)) % 10;

	return (verification_digit == ean[len - 1] - '0') ? SUCCESS : ERROR;
}

/**
 * Binary search in the sorted EAN index array.
 * @param sys pointer to the system state
 * @param ean the EAN string to search for
 * @return position if found, or -(insertion_point + 1) if not found
 */
static int bsearch_ean(System *sys, const char *ean) {

	int lo = 0, hi = sys->product_count - 1, mid, cmp;

	while (lo <= hi) {
		mid = (lo + hi) / 2;
		cmp = strcmp(sys->products[sys->sorted_ean[mid]].ean, ean);
		if (cmp == 0)
			return mid;
		if (cmp < 0)
			lo = mid + 1;
		else
			hi = mid - 1;
	}

	return -(lo + 1);
}

/**
 * Finds a product by EAN using binary search. O(log n).
 * @param sys pointer to the system state
 * @param ean the EAN string to search for
 * @return product index in products[], or PRODUCT_NOT_FOUND
 */
int find_product_idx(System *sys, const char *ean) {
	int pos = bsearch_ean(sys, ean);
	if (pos >= 0)
		return sys->sorted_ean[pos];
	return PRODUCT_NOT_FOUND;
}

/**
 * Inserts a product index into the sorted EAN array.
 * @param sys pointer to the system state
 * @param product_idx index of the new product in products[]
 */
void sorted_ean_insert(System *sys, int product_idx) {
	int pos = bsearch_ean(sys, sys->products[product_idx].ean);
	if (pos < 0)
		pos = -(pos + 1);
	memmove(&sys->sorted_ean[pos + 1], &sys->sorted_ean[pos],
	        (sys->product_count - pos) * sizeof(int));
	sys->sorted_ean[pos] = product_idx;
}

/**
 * Removes a product from products[], sorted_ean[], and updates
 * all indices in sorted_ean and the cart.
 * @param sys pointer to the system state
 * @param product_idx index of the product to remove
 */
void remove_product(System *sys, int product_idx) {
	int i, pos;
	pos = bsearch_ean(sys, sys->products[product_idx].ean);
	memmove(&sys->sorted_ean[pos], &sys->sorted_ean[pos + 1],
	        (sys->product_count - pos - 1) * sizeof(int));
	memmove(&sys->products[product_idx], &sys->products[product_idx + 1],
	        (sys->product_count - product_idx - 1) * sizeof(Product));
	sys->product_count--;
	for (i = 0; i < sys->product_count; i++) {
		if (sys->sorted_ean[i] > product_idx)
			sys->sorted_ean[i]--;
	}
	for (i = 0; i < sys->cart.count; i++) {
		if (sys->cart.items[i].product_idx > product_idx)
			sys->cart.items[i].product_idx--;
	}
}

/**
 * Frees all dynamically allocated memory in the system.
 * @param sys pointer to the system state
 */
void free_system(System *sys) {
	free(sys->cart.items);
	sys->cart.items = NULL;
	free_invoices(sys);
	ht_free(&sys->client_ht);
}

/**
 * Rounds a euro value to the nearest cent (round half up) + epsilon for
 * precision.
 * @param value monetary value in euros
 * @return value in cents as a long long
 */
long long round_to_cents(double value) {
	return (long long)(value * 100.0 + 0.5 + 1e-9);
}

/**
 * Calculates total price with IVA using integer arithmetic.
 * Converts price*qty to cents first, then applies IVA as integer
 * multiply+divide to avoid floating-point accumulation errors.
 * +50 for half round up, to avoid truncation.
 * @param price unit price in euros
 * @param quantity number of units
 * @param iva_rate IVA percentage
 * @return total price with IVA in cents
 */
long long calc_price_with_iva(double price, int quantity, int iva_rate) {
	long long base = round_to_cents(price * quantity);
	return (base * (100 + iva_rate) + 50) / CENTS_MULTIPLIER;
}
