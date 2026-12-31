#include "ciri.h"

wire_t *circuit_get_wire (circuit_t *circuit, uint32_t id)
{
	assert(circuit);

	return &circuit->wires[id];
}

module_t *circuit_get_module (circuit_t *circuit, uint32_t id)
{
	assert(circuit);

	return &circuit->modules[id];
}

static inline void wire_apply(circuit_t *circuit, uint32_t id)
{
	assert(circuit);
	assert(id < circuit->num_wires);

	wire_t *wire = circuit_get_wire(circuit, id);
	uint32_t mask = wire->mask;
	uint32_t in = circuit_get_module(circuit, wire->src)->out & mask;

	if (wire->shift < 0) {
		in   >>= -wire->shift;
		mask >>= -wire->shift;
	} else {
		in   <<= wire->shift;
		mask <<= wire->shift;
	}

	module_t *m = circuit_get_module(circuit, wire->dst);
	m->in &= ~mask;
	m->in |= in;
}

uint32_t circuit_eval (circuit_t *circuit, uint32_t in)
{
	circuit->in.out = in;
	for (uint32_t k = 0; k < circuit->in.num_wires; k++)
		wire_apply(circuit, circuit->in.first_wire + k);

	for (uint32_t i = 0; i < circuit->num_modules; i++) {
		// evaluate module
		module_t *m = circuit_get_module(circuit, i);
		m->eval(m);

		// update outgoin wires
		for (uint32_t k = 0; k < m->num_wires; k++)
			wire_apply(circuit, m->first_wire + k);
	}

	return circuit->out.in;
}
