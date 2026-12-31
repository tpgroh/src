#include <assert.h>
#include <stdio.h>

#define NS(n) n
#define COLOSSEUM_IMPLEMENTATION
#include <forge/colosseum.h>

void print_region_info(const RegionInfo info[static 1])
{
	printf("=== RegionInfo ===\n"
	       "page count : %zu\n"
	       "size       : %llu\n"
	       "capacity   : %llu\n"
	       "==================\n\n",
	       info->page_count,
	       info->size, info->capacity
	);
}

int main (int argc, char **argv) {
	Region region[1];
	RegionInfo info[1];

	region_init(region);

	int *ptr;
	ptr = (typeof(ptr)) region_alloc(region, sizeof(int));
	*ptr = 1337;

	printf("%d\n", *ptr);

	region_info(region, info);
	print_region_info(info);

	region_clear(region);
	region_info(region, info);
	print_region_info(info);

	region_release(region);
	region_info(region, info);
	print_region_info(info);

	return 0;
}
