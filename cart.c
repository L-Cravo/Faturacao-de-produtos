/**
 * Shopping cart management: add, remove, list, validate.
 * @file cart.c
 * @author ist1117782
 */
#include "cart.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * Finds a product in the cart using binary search by EAN. O(log n).
 * @param sys pointer to the system state
 * @param product_idx index of the product in products[]
 * @return position if found, or PRODUCT_NOT_FOUND if not found
 */
int cart_find(System *sys, int product_idx) {
	int lo = 0, hi = sys->cart.count - 1, mid, cmp;
	char *target = sys->products[product_idx].ean;
	while (lo <= hi) {
		mid = (lo + hi) / 2;
		cmp = strcmp(
			sys->products[sys->cart.items[mid].product_idx].ean,
			target);
		if (cmp == 0)
			return mid;
		if (cmp < 0)
			lo = mid + 1;
		else
			hi = mid - 1;
	}
	return PRODUCT_NOT_FOUND;
}

/**
 * Ensures the cart has capacity for at least one more item.
 * @param sys pointer to the system state
 */
static void cart_ensure_cap(System *sys) {
	Cart *c = &sys->cart;
	int new_cap;
	CartItem *tmp;
	if (c->count < c->capacity)
		return;
	new_cap = (c->capacity == 0) ? INIT_CAP : c->capacity * CAP_MULTIPLIER;
	tmp = realloc(c->items, new_cap * sizeof(CartItem));
	if (tmp == NULL) {
		puts(ENOMEMORY);
		free_system(sys);
		exit(EXIT_SUCCESS);
	}
	c->items = tmp;
	c->capacity = new_cap;
}

/**
 * Inserts a new product into the cart in sorted EAN order.
 * @param sys pointer to the system state
 * @param product_idx index of the product in products[]
 * @param quantity initial quantity
 * @return index of the inserted item in cart
 */
int cart_insert(System *sys, int product_idx, int quantity) {
	Cart *c = &sys->cart;
	char *ean = sys->products[product_idx].ean;
	int lo = 0, hi = c->count, mid;
	cart_ensure_cap(sys);
	while (lo < hi) {
		mid = (lo + hi) / 2;
		if (strcmp(sys->products[c->items[mid].product_idx].ean,
		           ean) < 0)
			lo = mid + 1;
		else
			hi = mid;
	}
	memmove(&c->items[lo + 1], &c->items[lo],
	        (c->count - lo) * sizeof(CartItem));
	c->items[lo].product_idx = product_idx;
	c->items[lo].quantity = quantity;
	c->count++;
	return lo;
}

/**
 * Validates the parameters for the 'a' command.
 * @param sys pointer to the system state
 * @param ean the EAN string of the product
 * @param quantity amount to add (positive) or remove (negative)
 * @return product index if valid, ERROR otherwise
 */
int validate_input(System *sys, char *ean, int quantity) {
	int ean_idx, cart_idx, cart_qty;
	if (validate_ean(ean) == ERROR) {
		puts(EINV_EAN);
		return ERROR;
	}
	ean_idx = find_product_idx(sys, ean);
	if (ean_idx == PRODUCT_NOT_FOUND) {
		printf("%s: %s\n", ean, ENO_PRODUCT);
		return ERROR;
	}
	if (quantity < 0) {
		cart_idx = cart_find(sys, ean_idx);
		cart_qty = (cart_idx >= 0) ?
			sys->cart.items[cart_idx].quantity : 0;
		if (cart_qty + quantity < 0) {
			puts(EINV_QTY);
			return ERROR;
		}
	}
	if (quantity > 0 && quantity > sys->products[ean_idx].stock) {
		puts(ENO_STOCK);
		return ERROR;
	}
	return ean_idx;
}

/**
 * Prints one cart item line with IVA calculation.
 * @param sys pointer to the system state
 * @param pidx product index in products[]
 * @param qty quantity to display
 */
static void print_cart_item(System *sys, int pidx, int qty) {
	char iva = sys->products[pidx].iva;
	double price = sys->products[pidx].price;
	long long cents = calc_price_with_iva(price, qty,
	                      sys->iva_rates[iva - 'A']);
	printf("%c %.2f %d %lld.%02lld %s\n", iva, price, qty,
	       cents / CENTS_MULTIPLIER, cents % CENTS_MULTIPLIER, sys->products[pidx].desc);
}

/**
 * Prints all items in the cart with quantity > 0.
 * @param sys pointer to the system state
 */
void print_cart(System *sys) {
	int i;
	for (i = 0; i < sys->cart.count; i++) {
		if (sys->cart.items[i].quantity == 0)
			continue;
		print_cart_item(sys, sys->cart.items[i].product_idx,
		                sys->cart.items[i].quantity);
	}
}

/**
 * Executes the 'a' command: add/remove products from the cart.
 * @param sys pointer to the system state
 * @param input the full command line
 */
void cmd_a(System *sys, char *input) {
	char arg1[MAXEAN], arg2[MAXEAN], *ean = NULL;
	int arg_num, product_idx, quantity = 0, cart_idx;
	arg_num = sscanf(input, "a %s %s", arg1, arg2);
	if (arg_num == 0 || arg_num == EOF) {
		print_cart(sys);
		return;
	}
	if (arg_num == 1) {
		ean = arg1;
		quantity = 1;
	} else {
		ean = arg2;
		quantity = atoi(arg1);
	}
	product_idx = validate_input(sys, ean, quantity);
	if (product_idx == ERROR)
		return;
	cart_idx = cart_find(sys, product_idx);
	if (cart_idx >= 0)
		sys->cart.items[cart_idx].quantity += quantity;
	else
		cart_idx = cart_insert(sys, product_idx, quantity);
	sys->products[product_idx].stock -= quantity;
	sys->products[product_idx].sold += quantity;
	print_cart_item(sys, product_idx,
	                sys->cart.items[cart_idx].quantity);
}
