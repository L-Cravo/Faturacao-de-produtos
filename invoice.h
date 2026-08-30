/**
 * Invoice command declarations.
 * @file invoice.h
 * @author ist1117782
 */
#ifndef INVOICE_H
#define INVOICE_H

#include "defs.h"

void cmd_r(System *sys, char *input);
void cmd_f(System *sys, char *input);
void cmd_c(System *sys, char *input);
void cmd_d(System *sys, char *input);
int invoice_array_add(InvoiceArray *arr, Invoice inv);
void free_invoices(System *sys);

#endif
