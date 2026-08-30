/**
 * Client hash table with chaining and invoice linked lists.
 * @file hashtable.c
 * @author ist1117782
 */
#include "hashtable.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * Computes the djb2 hash of a string.
 * @param str the string to hash
 * @return hash value modulo HASH_SIZE
 */
unsigned int hash_string(const char *str) {
	unsigned int hash = DJB2_INIT;
	int c;
	while ((c = *str++))
		hash = ((hash << 5) + hash) + c;
	return hash % HASH_SIZE;
}

/**
 * Finds a client by name in the hash table.
 * @param ht pointer to the hash table
 * @param name the client name to search for
 * @return pointer to client node, or NULL if not found
 */
ClientNode *ht_find_client(ClientHashTable *ht, const char *name) {
	unsigned int idx = hash_string(name);
	ClientNode *node = ht->buckets[idx];
	while (node != NULL) {
		if (strcmp(node->name, name) == 0)
			return node;
		node = node->next;
	}
	return NULL;
}

/**
 * Inserts a new client or returns an existing one.
 * @param ht pointer to the hash table
 * @param name the client name
 * @return pointer to the client node, or NULL on allocation failure
 */
ClientNode *ht_insert_client(ClientHashTable *ht, const char *name) {
	ClientNode *node = ht_find_client(ht, name);
	unsigned int idx;
	if (node != NULL)
		return node;
	node = malloc(sizeof(ClientNode));
	if (node == NULL)
		return NULL;
	node->name = malloc(strlen(name) + 1);
	if (node->name == NULL) {
		free(node);
		return NULL;
	}
	strcpy(node->name, name);
	node->invoices = NULL;
	node->invoice_tail = NULL;
	idx = hash_string(name);
	node->next = ht->buckets[idx];
	ht->buckets[idx] = node;
	ht->client_count++;
	return node;
}

/**
 * Adds an invoice index to a client's invoice list. O(1) via tail pointer.
 * @param client pointer to the client node
 * @param invoice_idx index of the invoice in the invoice array
 * @param sys pointer to the system state (for cleanup on OOM)
 */
void ht_add_invoice_to_client(ClientNode *client, int invoice_idx,
                              System *sys) {
	InvoiceNode *node = malloc(sizeof(InvoiceNode));
	if (node == NULL) {
		puts(ENOMEMORY);
		free_system(sys);
		exit(EXIT_SUCCESS);
	}
	node->invoice_idx = invoice_idx;
	node->next = NULL;
	if (client->invoice_tail != NULL)
		client->invoice_tail->next = node;
	else
		client->invoices = node;
	client->invoice_tail = node;
}

/**
 * Removes an invoice index from a client's invoice list.
 * @param client pointer to the client node
 * @param idx invoice index to remove
 */
void ht_remove_invoice_from_client(ClientNode *client, int idx) {
	InvoiceNode *prev = NULL, *curr = client->invoices;
	while (curr != NULL) {
		if (curr->invoice_idx == idx) {
			if (prev == NULL)
				client->invoices = curr->next;
			else
				prev->next = curr->next;
			if (curr == client->invoice_tail)
				client->invoice_tail = prev;
			free(curr);
			return;
		}
		prev = curr;
		curr = curr->next;
	}
}

/**
 * Frees all memory used by the hash table.
 * @param ht pointer to the hash table
 */
void ht_free(ClientHashTable *ht) {
	int i;
	for (i = 0; i < HASH_SIZE; i++) {
		ClientNode *client = ht->buckets[i];
		while (client != NULL) {
			ClientNode *nc = client->next;
			InvoiceNode *inv = client->invoices;
			while (inv != NULL) {
				InvoiceNode *ni = inv->next;
				free(inv);
				inv = ni;
			}
			free(client->name);
			free(client);
			client = nc;
		}
	}
}

/**
 * Collects all client pointers into an output array for sorting.
 * @param ht pointer to the hash table
 * @param out array to fill with client pointers
 * @return number of clients collected
 */
int ht_collect_clients(ClientHashTable *ht, ClientNode **out) {
	int i, count = 0;
	for (i = 0; i < HASH_SIZE; i++) {
		ClientNode *node = ht->buckets[i];
		while (node != NULL) {
			out[count++] = node;
			node = node->next;
		}
	}
	return count;
}
