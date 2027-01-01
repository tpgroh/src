#include "ciri.h"

/* TODO:
- gen_wire
- gen_stmt

stmt should first recursivly create subcircuit of the module used, if any (opt_module)
we dont have to keep track of instances, as ast_pin_t already links to the assignment statement.
thus we only have to add the id's to the ast to loop up the right module id for instances
we have to keep track what module id is currently visited to link `in` correctly.
I dont know right now how `out` should be linked

a ← m p1 ... pn;

in generating circuit of m:
replace in.r with (p1 ... pn).r

after returning from gen m:
replace a with the wires into out that are found in m
so out.r ← X in m with Y ← a.r2 will instead generate a wire Y ← X
*/

typedef struct gen_t {
	uint32_t cur_module;
	uint32_t cur_wire;
} gen_t;

static void gen_wire (gen_t *g, ast_wire_t* wire)
{
	assert(g);
	assert(wire);
}

static void gen_circuit (gen_t *g, ast_queue_t *circuit);
static void gen_stmt (gen_t *g, ast_stmt_t* stmt)
{
	assert(g);
	assert(stmt);

	if (stmt->opt_module) {
		gen_circuit(g, &stmt->opt_module->circuit);
		// TODO wires from sub circuit
	} else {
	}
}

static void gen_circuit (gen_t *g, ast_queue_t *circuit)
{
	assert(g);
	assert(circuit);

	ast_node_t *node;
	SIMPLEQ_FOREACH(node, circuit, entry)
		switch (node->kind) {
		case AST_WIR: gen_wire(g, (ast_wire_t*) node); break;
		case AST_STM: gen_wire(g, (ast_stmt_t*) node); break;
		default: assert(0);
		}
}

void gen (Region *region, circuit_t *circuit, const ast_t *ast)
{
	assert(region);
	assert(circuit);
	assert(ast);

	circuit->num_wires = 0; // TODO
	circuit->num_modules = ast->module.num_sub_modules + 2;

	// allocate the arrays
	circuit->wires = region_alloc(circuit->num_wires * sizeof(circuit->wires[0]));
	if (circuit->wires == NULL) die("could not allocate");

	circuit->modules = region_alloc(circuit->num_modules * sizeof(circuit->modules[0]));
	if (circuit->modules == NULL) die("could not allocate");

	// setup in and out module
	circuit->modules[0] = {
		.name = "in",
		.num_wires = 0;
	};
	circuit->modules[circuit->num_modules-1] = {
		.name = "out",
		.num_wires = 0;
	};

	// generate circuit
	gen_t g = { .cur_module = 1, .cur_wire = 0 };
	gen_circuit(&g, &ast->module.circuit);
	assert(g.cur_module == circuit->num_modules);
	assert(g.cur_wire = circuit->num_wires);
}
