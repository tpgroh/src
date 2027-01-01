#include "ciri.h"

static void emit_pins (FILE *stream, const ast_pin_t *pins)
{
	assert(stream);
	assert(pins);

	fprintf(stream, "%s.%u-%u", pins->instance, pins->range_start, pins->range_end);
}

static void emit_stmt (FILE *stream, const ast_stmt_t *stmt)
{
	assert(stream);
	assert(stmt);

	fprintf(stream, "    %s ← %s", stmt->instance, stmt->module_name);
	for (uint8_t i = 0; i < stmt->num_pins; i++) {
		fprintf(stream, " ");
		emit_pins(stream, &stmt->pins[i]);
	}
	fprintf(stream, " @ %d %d;\n", (int) stmt->gui_pos.x, (int) stmt->gui_pos.y);
}

static void emit_wire (FILE *stream, const ast_wire_t *wire)
{
	assert(stream);
	assert(wire);

	fprintf(stream, "    ");
	emit_pins(stream, &wire->dst);
	fprintf(stream, " ← ");
	emit_pins(stream, &wire->src);
	fprintf(stream, ";\n");
}

static void emit_circuit (FILE *stream, const ast_queue_t *circuit)
{
	assert(stream);
	assert(circuit);

	fprintf(stream, "{\n");
	const ast_node_t *node;
	SIMPLEQ_FOREACH(node, circuit, entry)
		switch (node->kind) {
		case AST_STM: emit_stmt(stream, (const ast_stmt_t*) node); break;
		case AST_WIR: emit_wire(stream, (const ast_wire_t*) node); break;
		default: assert(0);
		}
	fprintf(stream, "}\n\n");
}

static void emit_module (FILE *stream, const ast_module_t *module)
{
	assert(stream);
	assert(module);

	fprintf(stream, "module %s", module->name);
	emit_circuit(stream, &module->circuit);
}

void emit (FILE *stream, const ast_t *ast)
{
	assert(stream);
	assert(ast);

	const ast_node_t *node;
	SIMPLEQ_FOREACH(node, &ast->modules, entry) {
		assert(node->kind == AST_MOD);
		emit_module(stream, (const ast_module_t*) node);
	}

	emit_circuit(stream, &ast->module.circuit);
}
