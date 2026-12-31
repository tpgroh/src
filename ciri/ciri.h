#ifndef CIRI_CIRI_H
#define CIRI_CIRI_H

#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <sys/queue.h>
#include <stdlib.h>

#define MODULE_NAME_LEN 16

#include "forge.h"

typedef struct wire_t {
	/* module indices */
	uint32_t src;
	uint32_t dst;
	uint32_t mask;
	uint8_t shift;
} wire_t;

typedef struct module_t module_t;
typedef void (*module_eval_fn)(module_t *);
struct module_t {
	uint32_t in;                //< state of input pins
	uint32_t out;               //< state of output pins
	uint32_t first_wire;        //< id of first outgoing wire
	uint8_t  num_in;            //< number of input pins
	uint8_t  num_out;           //< number of output pins
	uint8_t  num_wires;         //< number of outgoing wires
	char name[MODULE_NAME_LEN]; //< name
	module_eval_fn eval;        //< eval function
};

typedef struct circuit_t {
	module_t in;
	module_t out;
	wire_t   *wires;
	module_t *modules;
	uint32_t num_wires;
	uint32_t num_modules;
} circuit_t;


wire_t *circuit_get_wire (circuit_t *circuit, uint32_t id);
module_t *circuit_get_module (circuit_t *circuit, uint32_t id);
int parse (FILE *stream, Region *scratch);

#define die(...) do { \
	error(__VA_ARGS__); \
	exit(1); \
} while (0)

#endif
