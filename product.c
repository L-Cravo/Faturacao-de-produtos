/**
 * Product management: register, update, list, wildcard search.
 * @file product.c
 * @author ist1117782
 */
#include "product.h"
#include "cart.h"
#include "utils.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

/**
 * Checks if a description is valid (starts with uppercase, fits).
 * @param input the full command line
 * @param desc the description string
 * @param read_items bytes consumed by sscanf
 * @return SUCCESS if valid, ERROR otherwise
 */
static int validate_desc(char *input, char *desc, int read_items) {
	unsigned char c1 = desc[0], c2 = desc[1];
	int upper = isupper(c1) ||
		(c1 == 0xC3 && c2 >= 0x80 && c2 <= 0x9E &&
		 c2 != 0x97);
	if ((input[read_items] != '\0' &&
	     input[read_items] != '\n') || !upper) {
		puts(EINV_DESC);
		return ERROR;
	}
	return SUCCESS;
}

/**
 * Validates all parameters for the 'p' command.
 * @param sys pointer to the system state
 * @param input the full command line
 * @param ean the EAN string
 * @param iva the IVA class letter
 * @param price the product price
 * @param desc the product description
 * @param quantity amount to add to stock
 * @param read_items number of bytes consumed by sscanf
 * @return SUCCESS if all valid, ERROR otherwise
 */
int validate_cmd_p_parameters(System *sys, char *input, char *ean,
                              char iva, double price, char *desc,
                              int quantity, int read_items) {
	if (validate_ean(ean) == ERROR) {
		puts(EINV_EAN);
		return ERROR;
	}
	if (!sys->iva_defined[iva - 'A']) {
		puts(EINV_IVA);
		return ERROR;
	}
	if (price <= 0) {
		puts(EINV_PRICE);
		return ERROR;
	}
	if (quantity < 0) {
		puts(EINV_QTY);
		return ERROR;
	}
	return validate_desc(input, desc, read_items);
}

/**
 * Validates if a product can be created or updated.
 * Checks for cart conflicts and capacity limits.
 * @param sys pointer to the system state
 * @param ean the EAN string
 * @param price the new price to set
 * @return product index, PRODUCT_NOT_FOUND for new, or ERROR
 */
int validate_product(System *sys, char *ean, double price) {
	int ean_idx = find_product_idx(sys, ean);
	int cart_idx;
	double diff;
	if (ean_idx >= 0) {
		cart_idx = cart_find(sys, ean_idx);
		if (cart_idx >= 0) {
			diff = price - sys->products[ean_idx].price;
			if (diff < 0)
				diff = -diff;
			if (diff > PRICE_EPS) {
				puts(EPRODUCT_INUSE);
				return ERROR;
			}
		}
	}
	if (ean_idx == PRODUCT_NOT_FOUND &&
	    sys->product_count >= MAXPRODUCTS) {
		puts(EINV_PRODUCT);
		return ERROR;
	}
	return ean_idx;
}

/**
 * Executes the 'p' command: register or update a product.
 * @param sys pointer to the system state
 * @param input the full command line
 */
void cmd_p(System *sys, char *input) {
	char ean[MAXEAN], desc[MAXDESC], iva;
	double price;
	int quantity, read_items, product_idx;
	sscanf(input, "p %s %c %lf %d %50[^\n]%n", ean, &iva, &price,
	       &quantity, desc, &read_items);
	if (validate_cmd_p_parameters(sys, input, ean, iva, price, desc,
	                              quantity, read_items) == ERROR)
		return;
	product_idx = validate_product(sys, ean, price);
	if (product_idx == ERROR)
		return;
	if (product_idx != PRODUCT_NOT_FOUND) {
		sys->products[product_idx].price = price;
		sys->products[product_idx].iva = iva;
		sys->products[product_idx].stock += quantity;
		strcpy(sys->products[product_idx].desc, desc);
	} else {
		product_idx = sys->product_count;
		strcpy(sys->products[product_idx].ean, ean);
		strcpy(sys->products[product_idx].desc, desc);
		sys->products[product_idx].iva = iva;
		sys->products[product_idx].price = price;
		sys->products[product_idx].stock = quantity;
		sys->products[product_idx].sold = 0;
		sorted_ean_insert(sys, product_idx);
		sys->product_count++;
	}
	printf("%d\n", sys->products[product_idx].stock);
}

/**
 * Checks if text matches a wildcard pattern (* and ?).
 * @param pattern the pattern with optional * and ? wildcards
 * @param text the string to match against
 * @return SUCCESS if it matches, FALSE otherwise
 */
int match_wildcard(const char *pattern, const char *text) {
	if (*pattern == '\0')
		return *text == '\0';
	if (*pattern == '?') {
		if (*text == '\0')
			return FALSE;
		return match_wildcard(pattern + 1, text + 1);
	}
	if (*pattern == '*') {
		if (match_wildcard(pattern + 1, text))
			return SUCCESS;
		if (*text != '\0' && match_wildcard(pattern, text + 1))
			return SUCCESS;
		return FALSE;
	}
	if (*pattern == *text)
		return match_wildcard(pattern + 1, text + 1);
	return FALSE;
}

/**
 * Prints a single product information line.
 * @param p pointer to the product
 */
static void print_product(Product *p) {
	printf("%s %c %.2f %d %d %s\n", p->ean, p->iva, p->price,
	       p->sold, p->stock, p->desc);
}

/**
 * Lists all products with stock > 0, by order of creation.
 * @param sys pointer to the system state
 */
static void list_all(System *sys) {
	int i, found = FALSE;
	for (i = 0; i < sys->product_count; i++) {
		if (sys->products[i].stock > 0) {
			found = SUCCESS;
			print_product(&sys->products[i]);
		}
	}
	if (!found)
		printf("*: %s\n", ENO_PRODUCT);
}

/**
 * Lists products whose EAN matches a wildcard pattern.
 * @param sys pointer to the system state
 * @param token the wildcard pattern
 */
static void list_pattern(System *sys, char *token) {
	int i, found = FALSE;
	for (i = 0; i < sys->product_count; i++) {
		if (match_wildcard(token, sys->products[i].ean)) {
			found = SUCCESS;
			if (sys->products[i].stock > 0)
				print_product(&sys->products[i]);
		}
	}
	if (!found)
		printf("%s: %s\n", token, ENO_PRODUCT);
}

/**
 * Executes the 'l' command: list products.
 * @param sys pointer to the system state
 * @param input the full command line
 */
void cmd_l(System *sys, char *input) {
	char *token;
	token = strtok(input, " \n\t");
	token = strtok(NULL, " \n\t");
	if (token == NULL) {
		list_all(sys);
		return;
	}
	while (token != NULL) {
		list_pattern(sys, token);
		token = strtok(NULL, " \n\t");
	}
}
