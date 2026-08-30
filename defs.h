/**
 * Constants, error messages, and type definitions.
 * @file defs.h
 * @author ist1117782
 */
#ifndef DEFS_H
#define DEFS_H

#define MAXPRODUCTS 10000
#define MAXEAN 14
#define MAXDESC 51
#define BUFMAX 65535
#define HASH_SIZE 1009
#define INIT_CAP 4
#define CAP_MULTIPLIER 2
#define MAX_IVA_CODES 26
#define DJB2_INIT 5381
#define PRICE_EPS 0.001
#define CENTS_MULTIPLIER 100
#define ERROR_KEYWORD_LEN 5
#define DEFAULT_NIF 999999999
#define NIF_MIN 100000000
#define NIF_MAX 999999999
#define DEFAULT_CLIENT "Cliente final"
#define DEFAULT_CLIENT_LEN 13

/* Error messages */
#define ENOMEMORY "No memory."
#define EINV_EAN "invalid ean"
#define EINV_IVA "invalid iva"
#define EINV_PRICE "invalid price"
#define EINV_QTY "invalid quantity"
#define EINV_DESC "invalid description"
#define EINV_PRODUCT "invalid product"
#define EPRODUCT_INUSE "product in use"
#define ENO_STOCK "no stock"
#define ENO_PRODUCT "no such product"
#define EINV_NAME "invalid name"
#define ENO_NIF "no such nif"
#define ENO_INVOICE "no such invoice"
#define ENO_CLIENT "no such client"

/** Product stored in the system. */
typedef struct {
	char ean[MAXEAN];
	char desc[MAXDESC];
	char iva;
	double price;
	int stock;
	int sold;
} Product;

/** Invoice record (soft-deleted when removed). */
typedef struct {
	int number;
	int quantity;
	long long total;
	int nif;
	char *client_name;
	int deleted;
} Invoice;

/** Dynamic array of invoices. */
typedef struct {
	Invoice *items;
	int count;
	int capacity;
} InvoiceArray;

/** Node linking an invoice to a client in the hash table. */
typedef struct invoice_node {
	int invoice_idx;
	struct invoice_node *next;
} InvoiceNode;

/** Client entry in the hash table (chaining). */
typedef struct client_node {
	char *name;
	InvoiceNode *invoices;
	InvoiceNode *invoice_tail;
	struct client_node *next;
} ClientNode;

/** Hash table of clients indexed by name. */
typedef struct {
	ClientNode *buckets[HASH_SIZE];
	int client_count;
} ClientHashTable;

/** Single item in the shopping cart. */
typedef struct {
	int product_idx;
	int quantity;
} CartItem;

/** Dynamic array cart, sorted by EAN. */
typedef struct {
	CartItem *items;
	int count;
	int capacity;
} Cart;

/** Global system state. */
typedef struct {
	Product products[MAXPRODUCTS];
	int product_count;
	int sorted_ean[MAXPRODUCTS];
	Cart cart;
	InvoiceArray invoices;
	ClientHashTable client_ht;
	int next_invoice_num;
	int total_items_sold;
	long long total_invoiced;
	int iva_rates[MAX_IVA_CODES];
	int iva_defined[MAX_IVA_CODES];
} System;

#endif
