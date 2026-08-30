/**
 * Client hash table function declarations.
 * @file hashtable.h
 * @author ist1117782
 */
#ifndef HASHTABLE_H
#define HASHTABLE_H

#include "defs.h"

unsigned int hash_string(const char *str);
ClientNode *ht_find_client(ClientHashTable *ht, const char *name);
ClientNode *ht_insert_client(ClientHashTable *ht, const char *name);
void ht_add_invoice_to_client(ClientNode *client, int invoice_idx,
                              System *sys);
void ht_remove_invoice_from_client(ClientNode *client, int idx);
void ht_free(ClientHashTable *ht);
int ht_collect_clients(ClientHashTable *ht, ClientNode **out);

#endif
