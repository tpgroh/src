#include <locale.h>
#include <wchar.h>

#include "ciri.h"

typedef struct token_t {
	union {
		uint8_t num;
		char    *id;
	};
	enum : uint8_t {
		TOK_LBR = 1,
		TOK_RBR, 
		TOK_MOD,
		TOK_IDN,
		TOK_NUM,
		TOK_SEM,
		TOK_INS,
		TOK_DOT,
		TOK_EOF
	} kind;
} token_t;

SIMPLEQ_HEAD(token_queue, token_t);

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
		case L'{': tok->kind = TOK_LBR; break;
		case L'}': tok->kind = TOK_RBR; break;
		case L'←': tok->kind = TOK_INS; break;
		case L'<':
			c = fgetwc(stream);
			if (c != L'-') die("expected `-` for `<-` token");
			tok->kind = TOK_INS;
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



/*
static void parse_file (FILE *stream);
static void parse_module (FILE *stream);
static void parse_circuit (FILE *stream);
static void parse_stmt (FILE *stream);
*/

int parse (FILE *stream, Region *scratch)
{
	assert(stream);
	assert(scratch);

	setlocale(LC_CTYPE, "");
	token_t tok;
	do {
		lex(stream, scratch, &tok);
		if (tok.kind == TOK_EOF) break;

		switch (tok.kind) {
		case TOK_LBR: printf("TOK {\n"); break;
		case TOK_RBR: printf("TOK }\n"); break;
		case TOK_MOD: printf("TOK module\n"); break;
		case TOK_IDN: printf("TOK idn %s\n", tok.id); break;
		case TOK_NUM: printf("TOK num %u\n", tok.num); break;
		case TOK_SEM: printf("TOK ;\n"); break;
		case TOK_INS: printf("TOK ←\n"); break;
		case TOK_DOT: printf("TOK .\n"); break;
		default: break;
			printf("TOK ?? kind = %u\n", tok.kind);
		}
	} while (1);

	return 0;

}
