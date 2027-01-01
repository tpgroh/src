#include <wchar.h>

#include "ciri.h"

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

		// one char tokens
		case L';': tok->kind = TOK_SEM; break;
		case L'.': tok->kind = TOK_DOT; break;
		case L'-': tok->kind = TOK_MIN; break;
		case L'{': tok->kind = TOK_LBR; break;
		case L'}': tok->kind = TOK_RBR; break;
		case L'#': tok->kind = TOK_COL; break;
		case L'@': tok->kind = TOK_POS; break;
		case L'←': tok->kind = TOK_ASN; break;

		// ASN alternative
		case L'<':
			c = fgetwc(stream);
			if (c != L'-') die("expected `-` for `<-` token");
			tok->kind = TOK_ASN;
			break;

		// IDN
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

		// NUM
		case L'0' ... L'9': {
			typeof(tok->num) num = 0;
			do { num = num * 10 + (typeof(num)) (c - L'0'); c = fgetwc(stream); }
			while (c >= L'0' && c <= L'9');
			ungetwc(c, stream);
			tok->kind = TOK_NUM;
			tok->num = num;
			break;
		}

		// normal widespace characters
		case L'\n':
		case L'\r':
		case L' ':
		case L'\t': break;

		// warn for everything else
		default: warn("skipping %lc", c);
		}

		if (tok->kind == 0) continue;
		return;
	}
}
