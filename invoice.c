/**
 * Invoice commands: billing, listing, deletion, summary.
 * @file invoice.c
 * @author ist1117782
 */
#include "invoice.h"
#include "cart.h"
#include "hashtable.h"
#include "utils.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ── Invoice array ────────────────────────────────────── */

/**
 * Appends an invoice to the dynamic array.
 * @param arr pointer to the invoice array
 * @param inv the invoice to append
 * @return index of the added invoice, or ERROR on failure
 */
int invoice_array_add(InvoiceArray *arr, Invoice inv) {
	int idx;
	if (arr->count == arr->capacity) {
		int cap = arr->capacity == 0 ? INIT_CAP : arr->capacity * CAP_MULTIPLIER;
		Invoice *tmp = realloc(arr->items, cap * sizeof(Invoice));
		if (tmp == NULL) {
			puts(ENOMEMORY);
			return ERROR;
		}
		arr->items = tmp;
		arr->capacity = cap;
	}
	idx = arr->count;
	arr->items[idx] = inv;
	arr->count++;
	return idx;
}

/**
 * Frees all invoice client_name strings and the items array.
 * @param sys pointer to the system state
 */
void free_invoices(System *sys) {
	int i;
	for (i = 0; i < sys->invoices.count; i++)
		free(sys->invoices.items[i].client_name);
	free(sys->invoices.items);
	sys->invoices.items = NULL;
	sys->invoices.count = 0;
	sys->invoices.capacity = 0;
}

/* ── cmd_r ────────────────────────────────────────────── */

/**
 * Prints the billing summary for a single product.
 * @param sys pointer to the system state
 * @param ean the EAN string of the product
 */
static void cmd_r_product(System *sys, char *ean) {
	int idx;
	if (validate_ean(ean) == ERROR) {
		puts(EINV_EAN);
		return;
	}
	idx = find_product_idx(sys, ean);
	if (idx == PRODUCT_NOT_FOUND) {
		printf("%s: %s\n", ean, ENO_PRODUCT);
		return;
	}
	printf("%d %d %s\n", sys->products[idx].stock,
	       sys->products[idx].sold, sys->products[idx].desc);
}

/**
 * Prints the global billing summary and IVA table.
 * @param sys pointer to the system state
 */
static void cmd_r_global(System *sys) {
	int i;
	long long c = sys->total_invoiced;
	printf("%d %d %lld.%02lld\n", sys->total_items_sold,
	       sys->next_invoice_num - 1, c / CENTS_MULTIPLIER, c % CENTS_MULTIPLIER);
	for (i = 0; i < MAX_IVA_CODES; i++) {
		if (sys->iva_defined[i])
			printf("%c %d%%\n", 'A' + i, sys->iva_rates[i]);
	}
}

/**
 * Executes the 'r' command: billing summary.
 * @param sys pointer to the system state
 * @param input the full command line
 */
void cmd_r(System *sys, char *input) {
	char ean[MAXEAN];
	if (sscanf(input, "r %s", ean) == 1)
		cmd_r_product(sys, ean);
	else
		cmd_r_global(sys);
}

/* ── cmd_f parsing helpers ────────────────────────────── */

/**
 * Validates that a client name starts with a letter.
 * @param name pointer to the start of the name
 * @param len length of the name in bytes
 * @return SUCCESS if valid, ERROR if invalid (error already printed)
 */
static int validate_name(char *name, int len) {
	if (len == 0 || !isalpha((unsigned char)*name)) {
		puts(EINV_NAME);
		return ERROR;
	}
	return SUCCESS;
}

/**
 * Checks if the name is the special "error" keyword.
 * @param name pointer to the name string
 * @param len length of the name
 * @return SUCCESS if it is "error", FALSE otherwise
 */
static int is_error_name(char *name, int len) {
	if (len == ERROR_KEYWORD_LEN && strncmp(name, "error", ERROR_KEYWORD_LEN) == 0)
		return SUCCESS;
	return FALSE;
}

/**
 * Converts a valid parse result to 0 if the name is "error".
 * @param result the parse result (SUCCESS or ERROR)
 * @param name pointer to the parsed name
 * @param len length of the parsed name
 * @return FALSE if error keyword, otherwise the original result
 */
static int check_error(int result, char *name, int len) {
	if (result == SUCCESS && is_error_name(name, len))
		return FALSE;
	return result;
}

/**
 * Parses a quoted name starting at the opening '"'.
 * @param ptr pointer to the '"' character
 * @param ns output: pointer to the start of the name
 * @param nl output: length of the name
 * @return SUCCESS if valid, ERROR if invalid (error already printed)
 */
static int parse_quoted_name(char *ptr, char **ns, int *nl) {
	ptr++;
	*ns = ptr;
	*nl = 0;
	while (ptr[*nl] != '"' && ptr[*nl] != '\0')
		(*nl)++;
	if (ptr[*nl] != '"') {
		puts(EINV_NAME);
		return ERROR;
	}
	return validate_name(*ns, *nl);
}

/**
 * Parses a NIF from the first token and a name from the rest.
 * @param ns pointer to the start of the NIF token
 * @param ne pointer past the end of the NIF token
 * @param rest pointer to the start of the name (after whitespace)
 * @param nif output: parsed NIF value
 * @param out_ns output: pointer to the start of the name
 * @param nl output: length of the name
 * @return SUCCESS if valid, ERROR on error (error already printed)
 */
static int parse_nif_and_name(char *ns, char *ne, char *rest,
                              int *nif, char **out_ns, int *nl) {
	char buf[MAXEAN];
	int val, slen = (int)(ne - ns);
	if (slen >= MAXEAN)
		slen = MAXEAN - 1;
	memcpy(buf, ns, slen);
	buf[slen] = '\0';
	val = atoi(buf);
	if (val < NIF_MIN || val > NIF_MAX) {
		printf("%s: %s\n", buf, ENO_NIF);
		return ERROR;
	}
	*nif = val;
	if (*rest == '"')
		return parse_quoted_name(rest, out_ns, nl);
	*out_ns = rest;
	*nl = strlen(rest);
	while (*nl > 0 && (*out_ns)[*nl - 1] == '\n')
		(*nl)--;
	return validate_name(*out_ns, *nl);
}

/**
 * Parses unquoted tokens from the 'f' input: decides whether
 * the first token is a NIF (two tokens) or a name (one token).
 * @param ptr pointer to the first non-whitespace character
 * @param nif output: parsed NIF value
 * @param ns output: pointer to the start of the client name
 * @param nl output: length of the client name
 * @return SUCCESS if valid, ERROR on error
 */
static int parse_f_tokens(char *ptr, int *nif,
                          char **ns, int *nl) {
	char *te = ptr, *rest;
	while (*te != ' ' && *te != '\t' && *te != '\n' && *te != '\0')
		te++;
	rest = te;
	while (*rest == ' ' || *rest == '\t')
		rest++;
	if (*rest != '\0' && *rest != '\n')
		return parse_nif_and_name(ptr, te, rest, nif, ns, nl);
	*ns = ptr;
	*nl = (int)(te - ptr);
	return validate_name(*ns, *nl);
}

/**
 * Parses the full input of the 'f' command, extracting NIF and name.
 * @param input the full command line
 * @param nif output: parsed NIF (DEFAULT_NIF if omitted)
 * @param ns output: pointer to the start of the client name
 * @param nl output: length of the client name
 * @return SUCCESS to proceed, FALSE for "error" keyword, ERROR on error
 */
static int parse_f_input(char *input, int *nif,
                         char **ns, int *nl) {
	int n = 0, result;
	char *ptr;
	*nif = DEFAULT_NIF;
	sscanf(input, "f %n", &n);
	ptr = input + (n > 0 ? n : 1);
	while (*ptr == ' ' || *ptr == '\t')
		ptr++;
	if (*ptr == '\0' || *ptr == '\n') {
		*ns = DEFAULT_CLIENT;
		*nl = DEFAULT_CLIENT_LEN;
		return SUCCESS;
	}
	if (*ptr == '"')
		result = parse_quoted_name(ptr, ns, nl);
	else
		result = parse_f_tokens(ptr, nif, ns, nl);
	return check_error(result, *ns, *nl);
}

/* ── cmd_f action helpers ─────────────────────────────── */

/**
 * Reverts all cart items back to stock and clears the cart.
 * @param sys pointer to the system state
 */
static void revert_cart(System *sys) {
	int i, pidx;
	for (i = 0; i < sys->cart.count; i++) {
		pidx = sys->cart.items[i].product_idx;
		sys->products[pidx].stock += sys->cart.items[i].quantity;
		sys->products[pidx].sold -= sys->cart.items[i].quantity;
	}
	sys->cart.count = 0;
}

/**
 * Sums up the total quantity and monetary value from the cart.
 * @param sys pointer to the system state
 * @param qty output: total number of items
 * @param val output: total monetary value with IVA
 */
static void calc_cart_totals(System *sys, int *qty, long long *val) {
	int i, pidx;
	char iva;
	*qty = 0;
	*val = 0;
	for (i = 0; i < sys->cart.count; i++) {
		pidx = sys->cart.items[i].product_idx;
		iva = sys->products[pidx].iva;
		*qty += sys->cart.items[i].quantity;
		*val += calc_price_with_iva(sys->products[pidx].price,
		        sys->cart.items[i].quantity,
		        sys->iva_rates[iva - 'A']);
	}
}

/**
 * Allocates and copies a client name string.
 * @param src source string (not null-terminated at len)
 * @param len number of bytes to copy
 * @param sys pointer to the system state (for error cleanup)
 * @return newly allocated null-terminated string
 */
static char *alloc_name(char *src, int len, System *sys) {
	char *name = malloc(len + 1);
	if (name == NULL) {
		puts(ENOMEMORY);
		free_system(sys);
		exit(EXIT_SUCCESS);
	}
	memcpy(name, src, len);
	name[len] = '\0';
	return name;
}

/**
 * Creates an invoice, adds it to the array and hash table,
 * updates counters, and prints the result.
 * @param sys pointer to the system state
 * @param nif client NIF
 * @param name pointer to the client name
 * @param name_len length of the client name
 * @param qty total quantity of items
 * @param val total value with IVA
 */
static void create_invoice(System *sys, int nif, char *name,
                           int name_len, int qty, long long val) {
	Invoice inv;
	ClientNode *client;
	inv.number = sys->next_invoice_num;
	inv.quantity = qty;
	inv.total = val;
	inv.nif = nif;
	inv.deleted = FALSE;
	inv.client_name = alloc_name(name, name_len, sys);
	if (invoice_array_add(&sys->invoices, inv) == ERROR) {
		free(inv.client_name);
		free_system(sys);
		exit(EXIT_SUCCESS);
	}
	client = ht_insert_client(&sys->client_ht, inv.client_name);
	if (client == NULL) {
		puts(ENOMEMORY);
		free_system(sys);
		exit(EXIT_SUCCESS);
	}
	ht_add_invoice_to_client(client, sys->invoices.count - 1, sys);
	sys->total_items_sold += qty;
	sys->total_invoiced += val;
	sys->next_invoice_num++;
	printf("%d %lld.%02lld %d\n", qty, val / CENTS_MULTIPLIER, val % CENTS_MULTIPLIER,
	       inv.number);
}

/**
 * Executes the 'f' command: bill the shopping cart.
 * @param sys pointer to the system state
 * @param input the full command line
 */
void cmd_f(System *sys, char *input) {
	int nif, name_len, result, qty;
	char *name;
	long long val;
	result = parse_f_input(input, &nif, &name, &name_len);
	if (result == ERROR)
		return;
	if (result == FALSE) {
		revert_cart(sys);
		return;
	}
	calc_cart_totals(sys, &qty, &val);
	create_invoice(sys, nif, name, name_len, qty, val);
	sys->cart.count = 0;
}

/* ── cmd_c helpers ────────────────────────────────────── */

/**
 * Merge step for merge sort of client pointers by name.
 * @param a the array to sort
 * @param t temporary buffer
 * @param l left bound (inclusive)
 * @param m midpoint
 * @param r right bound (exclusive)
 */
static void merge(ClientNode **a, ClientNode **t,
                  int l, int m, int r) {
	int i = l, j = m, k = l;
	while (i < m && j < r) {
		if (strcmp(a[i]->name, a[j]->name) <= 0)
			t[k++] = a[i++];
		else
			t[k++] = a[j++];
	}
	while (i < m)
		t[k++] = a[i++];
	while (j < r)
		t[k++] = a[j++];
	for (i = l; i < r; i++)
		a[i] = t[i];
}

/**
 * Merge sort for an array of client pointers.
 * @param a the array to sort
 * @param t temporary buffer of same size
 * @param l left bound (inclusive)
 * @param r right bound (exclusive)
 */
static void merge_sort(ClientNode **a, ClientNode **t,
                       int l, int r) {
	int m;
	if (r - l <= 1)
		return;
	m = (l + r) / 2;
	merge_sort(a, t, l, m);
	merge_sort(a, t, m, r);
	merge(a, t, l, m, r);
}

/**
 * Prints all non-deleted invoices for a given client.
 * @param sys pointer to the system state
 * @param cl pointer to the client node
 */
static void list_client_invoices(System *sys, ClientNode *cl) {
	InvoiceNode *n = cl->invoices;
	while (n != NULL) {
		Invoice *inv = &sys->invoices.items[n->invoice_idx];
		if (!inv->deleted)
			printf("%d %lld.%02lld %s\n", inv->number,
			       inv->total / CENTS_MULTIPLIER, inv->total % CENTS_MULTIPLIER,
			       inv->client_name);
		n = n->next;
	}
}

/**
 * Parses a client name from 'c' command input.
 * @param input the full command line
 * @param ns output: pointer to the start of the name
 * @param nl output: length of the name
 * @return SUCCESS if name found, FALSE if no name, ERROR if invalid
 */
static int parse_cmd_name(char *input, char **ns, int *nl) {
	int n = 0;
	char *ptr;
	sscanf(input, "c %n", &n);
	ptr = input + (n > 0 ? n : 1);
	while (*ptr == ' ' || *ptr == '\t')
		ptr++;
	if (*ptr == '\0' || *ptr == '\n')
		return FALSE;
	if (*ptr == '"')
		return parse_quoted_name(ptr, ns, nl);
	*ns = ptr;
	*nl = strlen(ptr);
	while (*nl > 0 && (*ns)[*nl - 1] == '\n')
		(*nl)--;
	return validate_name(*ns, *nl);
}

/**
 * Handles 'c <name>': lists invoices of one client.
 * @param sys pointer to the system state
 * @param ns pointer to the client name
 * @param nl length of the client name
 */
static void cmd_c_client(System *sys, char *ns, int nl) {
	char buf[BUFMAX];
	ClientNode *client;
	memcpy(buf, ns, nl);
	buf[nl] = '\0';
	client = ht_find_client(&sys->client_ht, buf);
	if (client == NULL) {
		printf("%s: %s\n", buf, ENO_CLIENT);
		return;
	}
	list_client_invoices(sys, client);
}

/**
 * Handles 'c' without arguments: lists all invoices sorted by name.
 * @param sys pointer to the system state
 */
static void cmd_c_all(System *sys) {
	ClientNode **clients, **tmp;
	int count, i;
	if (sys->client_ht.client_count == 0)
		return;
	clients = malloc(sys->client_ht.client_count *
	                 sizeof(ClientNode *));
	tmp = malloc(sys->client_ht.client_count *
	             sizeof(ClientNode *));
	if (clients == NULL || tmp == NULL) {
		free(clients);
		free(tmp);
		puts(ENOMEMORY);
		free_system(sys);
		exit(EXIT_SUCCESS);
	}
	count = ht_collect_clients(&sys->client_ht, clients);
	merge_sort(clients, tmp, 0, count);
	for (i = 0; i < count; i++)
		list_client_invoices(sys, clients[i]);
	free(clients);
	free(tmp);
}

/**
 * Executes the 'c' command: list invoices.
 * @param sys pointer to the system state
 * @param input the full command line
 */
void cmd_c(System *sys, char *input) {
	char *ns;
	int nl, result;
	result = parse_cmd_name(input, &ns, &nl);
	if (result == ERROR)
		return;
	if (result == SUCCESS)
		cmd_c_client(sys, ns, nl);
	else
		cmd_c_all(sys);
}

/* ── cmd_d helpers ────────────────────────────────────── */

/**
 * Deletes an invoice by number (soft delete).
 * @param sys pointer to the system state
 * @param arg the invoice number as a string
 */
static void cmd_d_invoice(System *sys, char *arg) {
	int num = atoi(arg);
	Invoice *inv;
	ClientNode *client;
	if (num < 1 || num > sys->invoices.count ||
	    sys->invoices.items[num - 1].deleted) {
		printf("%s: %s\n", arg, ENO_INVOICE);
		return;
	}
	inv = &sys->invoices.items[num - 1];
	printf("%lld.%02lld %d %s\n", inv->total / CENTS_MULTIPLIER,
	       inv->total % CENTS_MULTIPLIER, inv->nif, inv->client_name);
	inv->deleted = TRUE;
	client = ht_find_client(&sys->client_ht, inv->client_name);
	ht_remove_invoice_from_client(client, num - 1);
	sys->total_items_sold -= inv->quantity;
	sys->total_invoiced -= inv->total;
	free(inv->client_name);
	inv->client_name = NULL;
}

/**
 * Removes stock from a product, or deletes it entirely if stock
 * reaches zero.
 * @param sys pointer to the system state
 * @param arg the EAN string
 * @param qty the quantity to remove
 */
static void cmd_d_product(System *sys, char *arg, int qty) {
	int pidx;
	if (validate_ean(arg) == ERROR) {
		puts(EINV_EAN);
		return;
	}
	pidx = find_product_idx(sys, arg);
	if (pidx == PRODUCT_NOT_FOUND) {
		printf("%s: %s\n", arg, ENO_PRODUCT);
		return;
	}
	if (cart_find(sys, pidx) >= 0) {
		puts(EPRODUCT_INUSE);
		return;
	}
	if (qty <= 0 || qty > sys->products[pidx].stock) {
		puts(EINV_QTY);
		return;
	}
	sys->products[pidx].stock -= qty;
	printf("%d %s\n", sys->products[pidx].stock,
	       sys->products[pidx].desc);
	if (sys->products[pidx].stock == 0)
		remove_product(sys, pidx);
}

/**
 * Executes the 'd' command: delete an invoice or reduce product stock.
 * @param sys pointer to the system state
 * @param input the full command line
 */
void cmd_d(System *sys, char *input) {
	char arg[BUFMAX];
	int qty, n_args;
	n_args = sscanf(input, "d %s %d", arg, &qty);
	if (n_args == 1)
		cmd_d_invoice(sys, arg);
	else
		cmd_d_product(sys, arg, qty);
}
