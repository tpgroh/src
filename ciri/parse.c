#include <locale.h>

#include "ciri.h"

typedef struct ast_pin_list_t {
	SIMPLEQ_ENTRY(ast_pin_list_t) entry;
	ast_pin_t pin;
} ast_pin_list_t;

static const char* tokkind2str(uint8_t kind) {
	switch(kind) {
		case TOK_LBR: return "TOK_LBR";
		case TOK_RBR: return "TOK_RBR";
		case TOK_IDN: return "TOK_IDN";
		case TOK_NUM: return "TOK_NUM";
		case TOK_SEM: return "TOK_SEM";
		case TOK_ASN: return "TOK_ASN";
		case TOK_DOT: return "TOK_DOT";
		case TOK_MIN: return "TOK_MIN";
		case TOK_POS: return "TOK_POS";
		case TOK_COL: return "TOK_COL";
		case TOK_EOF: return "TOK_EOF";
		default:      return "TOK_???";
	}
}

static ast_module_t *lookup_module(ast_parse_t *p, const char* modulename)
{
	assert(p);

	ast_node_t *node;
	SIMPLEQ_FOREACH(node, &p->ast.modules, entry) {
		ast_module_t *module;
		module = (typeof(module)) node;
		if (strcmp(module->name, modulename) == 0)
			return module;
	}

	return NULL;
}

#define lex(p) do { \
	lex ((p)->stream, (p)->region, &(p)->tok); \
} while (0)
#define expect(p, b, ctx) do { \
	if ((p)->tok.kind != (b)) \
		die("expected to parse `%s` but got `%s` " ctx, tokkind2str((b)), tokkind2str((p)->tok.kind)); \
} while (0)

static void parse_pins (ast_parse_t *p)
{
	assert(p);
	assert(p->stream);
	assert(p->cur_module);
	assert(p->cur_pin);
	assert(p->region);

	expect(p, TOK_IDN, "while parsing `Pins`");
	if (strcmp(p->tok.id, "out") == 0)
		die("`Pins` instance must not be `out`");
	p->cur_pin->instance = p->tok.id;
	lex(p);
	expect(p, TOK_DOT, "while parsing `Pins`");
	lex(p);
	expect(p, TOK_NUM, "while parsing `Pins`");
	p->cur_pin->range_start = p->tok.num;
	lex(p);
	if (p->tok.kind == TOK_MIN) {
		lex(p);
		expect(p, TOK_NUM, "while parsing `Pins`");
		p->cur_pin->range_end = p->tok.num;
		lex(p);
	} else
		p->cur_pin->range_end = p->cur_pin->range_start;

	// find the stmt
	p->cur_pin->opt_stmt = NULL;
	ast_node_t *node;
	SIMPLEQ_FOREACH(node, &p->cur_module->circuit, entry) {
		if (node->kind != AST_STM) continue;
		ast_stmt_t *stmt;
		stmt = (typeof(stmt)) node;
		if (strcmp(stmt->instance, p->cur_pin->instance) == 0) {
			p->cur_pin->opt_stmt = stmt;
			break;
		}
	}
	if (p->cur_pin->opt_stmt == NULL && strcmp(p->cur_pin->instance, "in") != 0)
		die("instance `%s` was not assigned", p->cur_pin->instance);

}

static void parse_stmt (ast_parse_t *p)
{
	assert(p);
	assert(p->stream);
	assert(p->region);
	assert(p->cur_module);

	expect(p, TOK_IDN, "while parsing `Stmt`");
	char *instance = p->tok.id;
	lex(p);

	if (p->tok.kind == TOK_DOT) {
		ast_wire_t *wire;
		wire = region_alloc(p->region, sizeof(*wire));
		if (strcmp(instance, "out") != 0)
			die("wire `Stmt` should assign to `out`, got `%s` instead", instance);
		wire->head.kind = AST_WIR;
		wire->dst.instance = instance;
		lex(p);
		expect(p, TOK_NUM, "wile parsing `Stmt`");
		wire->dst.range_start = p->tok.num;
		lex(p);
		if (p->tok.kind == TOK_MIN) {
			lex(p);
			expect(p, TOK_NUM, "while parsing wire `Stmt`");
			wire->dst.range_end = p->tok.num;
			lex(p);
		} else
			wire->dst.range_end = wire->dst.range_start;
		expect(p, TOK_ASN, "while parsing wire `Stmt`");
		lex(p);
		assert(p->cur_pin == NULL);
		p->cur_pin = &wire->src;
		parse_pins(p);
		p->cur_pin = NULL;
		SIMPLEQ_INSERT_TAIL(&p->cur_module->circuit, &wire->head, entry);
	} else {
		expect(p, TOK_ASN, "while parsing assign `Stmt`");
		lex(p);
		expect(p, TOK_IDN, "while parsing assign `Stmt`");
		char *module_name = p->tok.id;
		lex(p);
		SIMPLEQ_HEAD(, ast_pin_list_t) pins;
		SIMPLEQ_INIT(&pins);
		size_t num_pins = 0;
		do {
			ast_pin_list_t *pin;
			pin = region_alloc(p->region, sizeof(*pin));
			if (pin == NULL) die("could not allocate");
			SIMPLEQ_INSERT_TAIL(&pins, pin, entry);
			assert(p->cur_pin == NULL);
			p->cur_pin = &pin->pin;
			parse_pins(p);
			p->cur_pin = NULL;
			num_pins++;
		} while (p->tok.kind == TOK_IDN);
		ast_stmt_t *stmt;
		stmt = region_alloc(p->region, sizeof(*stmt) + num_pins * sizeof(stmt->pins[0]));
		if (stmt == NULL) die("could not allocate");
		stmt->head.kind = AST_STM;
		stmt->instance = instance;
		stmt->module_name = module_name;
		stmt->gui_pos.x = 0.0f;
		stmt->gui_pos.y = 0.0f;
		stmt->opt_module = lookup_module(p, module_name);
		stmt->gui_color = COLOR_NODE_FILL;
		p->cur_module->num_sub_modules += stmt->opt_module ? stmt->opt_module->num_sub_modules : 1;
		stmt->num_pins = num_pins;
		size_t k = 0;
		ast_pin_list_t *pin;
		SIMPLEQ_FOREACH(pin, &pins, entry)
			memcpy(&stmt->pins[k++], &pin->pin, sizeof(pin->pin));
		assert(k == num_pins);
		SIMPLEQ_INSERT_TAIL(&p->cur_module->circuit, &stmt->head, entry);

		if (p->tok.kind == TOK_POS) {
			lex(p);
			bool neg;
			if (p->tok.kind == TOK_MIN) { neg = true; lex(p); }
			else neg = false;
			expect(p, TOK_NUM, "while parsing `Stmt`");
			stmt->gui_pos.x = neg ? - (float) p->tok.num : (float) p->tok.num;
			lex(p);
			if (p->tok.kind == TOK_MIN) { neg = true; lex(p); }
			else neg = false;
			expect(p, TOK_NUM, "while parsing `Stmt`");
			stmt->gui_pos.y = neg ? - (float) p->tok.num : (float) p->tok.num;
			lex(p);
		}
	}
	expect(p, TOK_SEM, "while parsing `Stmt`");
	lex(p);
}

static void parse_circuit (ast_parse_t *p)
{
	assert(p);
	assert(p->stream);
	assert(p->region);
	
	expect(p, TOK_LBR, "while parsing circuit");
	lex(p);
	while (p->tok.kind != TOK_RBR) parse_stmt(p);
	expect(p, TOK_RBR, "while parsing circuit");
	lex(p);
}

static void parse_module (ast_parse_t *p)
{
	assert(p);
	assert(p->stream);
	assert(p->region);

	expect(p, TOK_IDN, "while parsing module");
	if (strcmp(p->tok.id, "module") != 0)
		die("expected `%s` to have id `module` but got `%s`", tokkind2str(TOK_IDN), p->tok.id);

	lex(p);
	expect(p, TOK_IDN, "while parsing module");
	char *name = p->tok.id;

	ast_module_t *module;
	module = region_alloc(p->region, sizeof(*module));
	if (module == NULL) die("could not allocate");
	SIMPLEQ_INSERT_TAIL(&p->ast.modules, &module->head, entry);
	SIMPLEQ_INIT(&module->circuit);
	module->head.kind = AST_MOD;
	module->name = name;
	module->num_sub_modules = 0;

	lex(p);
	assert(p->cur_module == NULL);
	p->cur_module = module;
	parse_circuit(p);
	p->cur_module = NULL;
}

int parse (ast_parse_t *p)
{
	assert(p);
	assert(p->stream);
	assert(p->region);

	SIMPLEQ_INIT(&p->ast.modules);
	p->ast.module.name = "(top level)";
	SIMPLEQ_INIT(&p->ast.module.circuit);
	p->ast.module.num_sub_modules = 0;

	setlocale(LC_CTYPE, "");
	lex(p);
	assert(p->cur_module == NULL);
	while (p->tok.kind != TOK_LBR)
		parse_module(p);
	assert(p->cur_module == NULL);
	p->cur_module = &p->ast.module;
	parse_circuit(p);
	p->cur_module = NULL;
	
	return 0;

}
