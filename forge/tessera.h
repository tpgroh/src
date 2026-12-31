#ifndef FORGE_TESSERA_H
#define FORGE_TESSERA_H

/* === Tessera ===============================================================
 * Generic hashconsing/interning for any type
 * ===========================================================================
 */

#ifndef NS
# define NS(n) TESSERA_##n
#endif


#define TESSERA_DEFINE(TName, type)                                          \
typedef bool (*NS(Pool_##TName##_is_equal))(type*, type*);                   \
typedef bool (*NS(Pool_##TName##_add))(type*);                               \
                                                                             \
typedef struct NS(Pool_##TName) {                                            \
	NS(Pool_##TName##_is_equal) is_equal;                                \
	NS(Pool_##TName##_add)      add;                                     \
} NS(Pool_##TName);                                                          \
                                                                             \
NS(Pool_##TName) NS(Pool_##TName##_create) (void)






typedef struct 
typedef struct Pool {
	type* (*intern)(type*, type*);
} Pool;



typedef bool (*Pool_is_equal_fn)(void*, void*);
typedef bool (*Pool_add_fn)(void*, void*);

typedef struct Pool_String_VT {
	
} Pool_String_VT;

#endif
