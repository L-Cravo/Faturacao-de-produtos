/**
 * Main entry point: initialises the system and dispatches commands.
 * @file project.c
 * @author ist1117782
 */
#include "cart.h"
#include <stdlib.h>
#include "defs.h"
#include "invoice.h"
#include "product.h"
#include "utils.h"
#include <stdio.h>
#include <string.h>

/**
 * Loads the default IVA rates (A 0, B 6, C 13, D 23).
 * @param sys pointer to the system state
 */
static void init_default_iva(System *sys) {
	sys->iva_rates[0] = 0;
	sys->iva_defined[0] = TRUE;
	sys->iva_rates[1] = 6;
	sys->iva_defined[1] = TRUE;
	sys->iva_rates[2] = 13;
	sys->iva_defined[2] = TRUE;
	sys->iva_rates[3] = 23;
	sys->iva_defined[3] = TRUE;
}

/**
 * Loads IVA rates from a configuration file.
 * @param sys pointer to the system state
 * @param filename path to the IVA file
 */
static void init_file_iva(System *sys, char *filename) {
	char letra;
	int valor;
	FILE *f = fopen(filename, "r");
	while (fscanf(f, " %c %d", &letra, &valor) == 2) {
		sys->iva_defined[letra - 'A'] = TRUE;
		sys->iva_rates[letra - 'A'] = valor;
	}
	fclose(f);
}

/**
 * Dispatches a single command line to the appropriate handler.
 * @param sys pointer to the system state
 * @param buf the command line buffer
 */
static void process_cmd(System *sys, char *buf) {
	switch (buf[0]) {
	case 'a': cmd_a(sys, buf); break;
	case 'l': cmd_l(sys, buf); break;
	case 'p': cmd_p(sys, buf); break;
	case 'r': cmd_r(sys, buf); break;
	case 'f': cmd_f(sys, buf); break;
	case 'c': cmd_c(sys, buf); break;
	case 'd': cmd_d(sys, buf); break;
	default: break;
	}
}

/**
 * Program entry point. Initialises the system, reads commands
 * from stdin, and frees all memory before exiting.
 * @param argc argument count
 * @param argv argument vector (optional IVA file path)
 * @return EXIT_SUCCESS on success
 */
int main(int argc, char *argv[]) {
	char buf[BUFMAX];
	System sys;
	memset(&sys, 0, sizeof(System));
	sys.next_invoice_num = 1;
	if (argc == 1)
		init_default_iva(&sys);
	else
		init_file_iva(&sys, argv[1]);
	while (fgets(buf, BUFMAX, stdin) && buf[0] != 'q')
		process_cmd(&sys, buf);
	free_system(&sys);
	return EXIT_SUCCESS;
}
