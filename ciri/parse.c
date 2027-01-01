#include <locale.h>
#include <wchar.h>

#include "ciri.h"

typedef struct ast_pin_list_t {
	SLIST_ENTRY(ast_pin_list_t) entry;
	ast_pin_t pin;
} ast_pin_list_t;

const char* tokkind2str(uint8_t kind) {
	switch(kind) {
		case TOK_LBR: return "TOK_LBR";
		case TOK_RBR: return "TOK_RBR";
		case TOK_IDN: return "TOK_IDN";
		case TOK_NUM: return "TOK_NUM";
		case TOK_SEM: return "TOK_SEM";
		case TOK_ASN: return "TOK_ASN";
		case TOK_DOT: return "TOK_DOT";
		case TOK_MIN: return "TOK_MIN";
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

void lex (FILE *stream, Region *scratch, token_t *tok)
{
	assert(stream);
	assert(scratch);
	assert(tok);

	*tok = (typeof(*tok)) {0};
	wint_t c;
	while ((c = fgetwc(stream))) {
		if (c == WEOF) {
			tok->kind = TOK_EOF;
			return;
		}

		switch (c) {
		case L';': tok->kind = TOK_SEM; break;
		case L'.': tok->kind = TOK_DOT; break;
		case L'-': tok->kind = TOK_MIN; break;
		case L'{': tok->kind = TOK_LBR; break;
		case L'}': tok->kind = TOK_RBR; break;
		case L'←': tok->kind = TOK_ASN; break;
		case L'<':
			c = fgetwc(stream);
			if (c != L'-') die("expected `-` for `<-` token");
			tok->kind = TOK_ASN;
			break;
		case L'a' ... L'z':
		case L'A' ... L'Z': {
			long pos = ftell(stream);
			if (pos < 0) die("could not tell position in stream");
			size_t len = 0;
			wint_t first = c;
			do { c = fgetwc(stream); len++; }
			while ((c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9'));
			if (fseek(stream, pos, SEEK_SET) != 0) die("could not go back in stream");
			char *id = region_alloc(scratch, sizeof (char) * (len + 1));
			if (id == NULL) die("could not allocate string");
			id[0] = (char)first;
			for (size_t i = 1; i < len; i++) id[i] = (char) fgetwc(stream);
			id[len] = '\0';
			tok->kind = TOK_IDN;
			tok->id = id;
			break;
		}
		case L'0' ... L'9': {
			uint8_t num = 0;
			do { num = 10*num + (uint8_t) (L'0' - c); c = fgetwc(stream); }
			while (c >= L'0' && c <= L'9');
			ungetwc(c, stream);
			tok->kind = TOK_NUM;
			tok->num = num;
			break;
		}
		case L'\n':
		case L'\r':
		case L' ':
		case L'\t': break;
		default: warn("skipping %lc", c);
		}

		if (tok->kind == 0) continue;
		return;
	}
}

#define lex(p) do { \
	lex ((p)->stream, (p)->region, &(p)->tok); \
	info("next token is `%s`", tokkind2str((p)->tok.kind)); \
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
		SLIST_HEAD(, ast_pin_list_t) pins;
		SLIST_INIT(&pins);
		size_t num_pins = 0;
		do {
			ast_pin_list_t *pin;
			pin = region_alloc(p->region, sizeof(*pin));
			if (pin == NULL) die("could not allocate");
			SLIST_INSERT_HEAD(&pins, pin, entry);
			assert(p->cur_pin == NULL);
			p->cur_pin = &pin->pin;
			parse_pins(p);
			p->cur_pin = NULL;
			num_pins++;
		} while (p->tok.kind != TOK_SEM);
		ast_stmt_t *stmt;
		stmt = region_alloc(p->region, sizeof(*stmt) + num_pins * sizeof(stmt->pins[0]));
		if (stmt == NULL) die("could not allocate");
		stmt->head.kind = AST_STM;
		stmt->instance = instance;
		stmt->module_name = module_name;
		stmt->gui_pos.x = 0;
		stmt->gui_pos.y = 0;
		stmt->opt_module = lookup_module(p, module_name);
		stmt->gui_color = COLOR_NODE_FILL;
		p->cur_module->num_sub_modules += stmt->opt_module ? stmt->opt_module->num_sub_modules : 1;
		stmt->num_pins = num_pins;
		size_t k = 0;
		ast_pin_list_t *pin;
		SLIST_FOREACH(pin, &pins, entry)
			memcpy(&stmt->pins[k++], &pin->pin, sizeof(pin->pin));
		assert(k == num_pins);
		SIMPLEQ_INSERT_TAIL(&p->cur_module->circuit, &stmt->head, entry);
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
