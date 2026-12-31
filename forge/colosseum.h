#ifndef FORGE_COLOSSEUM_H
#define FORGE_COLOSSEUM_H

/*
 * === Colosseum =============================================================
 * This is a small and simple allocator for region based memory management.
 * ===========================================================================
 */

#include <stdalign.h> // provides alignas before C23
#include <stddef.h>
#include <stdint.h>

// the namespace defaults to COLOSSEUM
#ifndef NS
#  define NS(n) COLOSSEUM_##n
#endif

// minimum `Page` size is 64KiB
#ifndef COLOSSEUM_MIN_PAGE_SIZE
#  define COLOSSEUM_MIN_PAGE_SIZE	((size_t) 64 * 1024)
#endif

// maximum `Page` size for auto size increase is 4MiB
#ifndef COLOSSEUM_MAX_PAGE_SIZE
#  define COLOSSEUM_MAX_PAGE_SIZE	((size_t) 4 * 1024 * 1024)
#endif


// === forward type definitions ==============================================

typedef struct NS(Region) NS(Region);
typedef struct NS(Page)   NS(Page);

#ifndef NDEBUG
typedef struct NS(RegionInfo) NS(RegionInfo);
#endif


// === type definitions ======================================================

struct NS(Page) {
	NS(Page) *next;
	size_t size, capacity;
	alignas(max_align_t) uint8_t data[];
};

struct NS(Region) {
	NS(Page) *begin, *end;
	size_t next_page_size;
};

#ifndef NDEBUG
struct NS(RegionInfo) {
	uint64_t capacity, size;
	size_t page_count;
};
#endif


// === function declarations =================================================

/// initialize a `Region`
void NS(region_init) (NS(Region) *region);

/// clear a `Region`
void NS(region_clear) (NS(Region) *region);

/// release a `Region`
void NS(region_release) (NS(Region) *region);

/// allocate a part of the first fitting `Page` in a `Region`
void* NS(region_alloc) (NS(Region) *region, size_t size);

#ifndef NDEBUG
void NS(region_info) (NS(Region) *region, NS(RegionInfo) *info);
#endif


// === function definitions ==================================================

#ifdef COLOSSEUM_IMPLEMENTATION

#include <assert.h>
#include <sys/mman.h>
#include <unistd.h>

void NS(region_init) (NS(Region) *region)
{
	assert(region != NULL && "you have to give it a Region");

	region->begin          = NULL;
	region->end            = NULL;
	region->next_page_size = COLOSSEUM_MIN_PAGE_SIZE;
}

void NS(region_clear) (NS(Region) *region)
{
	assert(region != NULL && "you have to give it a Region");

	for (NS(Page) *page = region->begin;
	     page != NULL;
	     page = page->next)
		page->size = 0;

	region->next_page_size = COLOSSEUM_MIN_PAGE_SIZE;
}

void NS(region_release) (NS(Region) *region)
{
	assert(region != NULL && "you have to give it a Region");

	NS(Page) *next_page;
	for (NS(Page) *page = region->begin;
	     page != NULL;
	     page = next_page)
	{
		next_page = page->next;
		munmap(page, page->capacity + sizeof(NS(Page)));
	}

	region->begin = NULL;
	region->end   = NULL;
	region->next_page_size = COLOSSEUM_MIN_PAGE_SIZE;
}

static inline size_t _page_bytes_for(NS(Region) *region, size_t rounded)
{
	if (rounded > SIZE_MAX - sizeof(NS(Page))) return 0;
	size_t needed = sizeof(NS(Page)) + rounded;
	size_t bytes = needed > region->next_page_size ?
	               needed : region->next_page_size;
	size_t g = sysconf(_SC_PAGESIZE);
	if (bytes > SIZE_MAX - (g - 1)) return 0;
	return (bytes + g - 1) & ~(g - 1);
}

void* NS(region_alloc) (NS(Region) *region, size_t size)
{
	assert(region != NULL && "you have to give it a Region");

	// if size is to large we return NULL to prevent UB
	if (size > SIZE_MAX - (alignof(max_align_t) - 1)) return NULL;
	size_t rounded = (size + alignof(max_align_t) - 1) &
	                 ~(alignof(max_align_t) - 1);

	// find first `Page` with enough free space
	NS(Page) *page = region->begin;
	while (page != NULL && rounded > (page->capacity - page->size))
		page = page->next;

	// create new `Page` in `Region` if we did not find one with enough
	// space free
	if (page == NULL) {
		size_t capacity = _page_bytes_for(region, rounded);
		if (capacity == 0) return NULL;
		// TODO map region of size capacity
		NS(Page) *new_page = (NS(Page)*) mmap(NULL, capacity,
		                     PROT_READ | PROT_WRITE,
		                     MAP_PRIVATE | MAP_ANONYMOUS,
		                     -1, 0);
		
		new_page->next = NULL;
		new_page->size = 0;
		new_page->capacity = capacity - sizeof(NS(Page));

		if (page == NULL) region->begin     = new_page;
		else              region->end->next = new_page;
		region->end                         = new_page;
		page                                = new_page;

		// update next page size
		region->next_page_size = region->next_page_size < COLOSSEUM_MAX_PAGE_SIZE
		                         ? 2*region->next_page_size
		                         : COLOSSEUM_MAX_PAGE_SIZE;
	}

	// make the allocation
	void *ptr = page->data + page->size;
	page->size += rounded;
	assert(page->size <= page->capacity);

	return ptr;
}

#ifndef NDEBUG
void NS(region_info) (NS(Region) *region, NS(RegionInfo) *info)
{
	assert(region != NULL && "you have to give it a Region");
	assert(info != NULL && "you have to give it a RegionInfo");

	info->page_count = 0;
	info->size       = 0;
	info->capacity   = 0;

	for (NS(Page) *page = region->begin;
	     page != NULL;
	     page = page->next)
	{
		info->page_count++;
		info->size     += page->size;
		info->capacity += page->capacity;
	}
}
#endif

#endif
#endif
