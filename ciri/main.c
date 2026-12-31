#include "ciri.h"

int main (int argc, char **argv)
{
#ifndef NDEBUG
	printf("sizeof module_t  = %zu\n", sizeof(module_t));
	printf("sizeof wire_t    = %zu\n", sizeof(wire_t));
	printf("sizeof circuit_t = %zu\n", sizeof(circuit_t));
#endif

	Region scratch;
	region_init(&scratch);

	parse(stdin, &scratch);

#ifndef NDEBUG
	RegionInfo info;
	region_info(&scratch, &info);

	printf("=== RegionInfo ===\n"
	       "page count : %zu\n"
	       "size       : %llu\n"
	       "capacity   : %llu\n"
	       "==================\n\n",
	       info.page_count,
	       info.size, info.capacity
	);
#endif

	return EXIT_SUCCESS;
}
