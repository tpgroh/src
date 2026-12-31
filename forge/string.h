#ifndef FORGE_STRING_H
#define FORGE_STRING_H

/*
 * === Colosseum =============================================================
 * This is a small and simple allocator for region based memory management.
 * ===========================================================================
 */


// === forward type definitions ==============================================

typedef struct String String;
typedef struct StringView StringView;


// === type definitions ======================================================

struct String {
	size_t len, capacity;
	char data[];
};

struct StringView {
	const char *data;
	size_t len;
};


// === function declarations =================================================

bool string_isEqual (String *a, String *b);

bool stringview_isEqual (StringView a, StringView b);


// === function definitions ==================================================

#ifdef COLOSSEUM_IMPLEMENTATION

bool string_isEqual (String *a, String *b)
{
	assert(a != NULL && "argument should be a string");
	assert(b != NULL && "argument should be a string");

	if (a->len != b->len)
		return false;

	if (a->len > SIZE_MAX - (sizeof(size_t) -1))
		return false;

	size_t len = (a->len + sizeof(size_t) - 1) & ~ (sizeof(size_t) - 1);
	len /= sizeof(size_t); // TODO this can be replaced with a rshift
	size_t *ptr_a = (size_t*) a->data;
	size_t *ptr_b = (size_t*) b->data;

	for (; len; len--) {
		if (*ptr_a != *ptr_b)
			return false
		ptr_a++;
		ptr_b++;
	}

	return true;
}

bool stringview_isEqual (StringView a, StringView b)
{
	if (a.data == b.data) return a.len == b.len;

	return false; // TODO
}



#endif

#endif
