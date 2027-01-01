#include "ciri.h"

int main (int argc, char **argv)
{
#ifndef NDEBUG
	printf("struct name  | size\n");
	printf("-------------+-----\n");
	printf("wire_t       | %zu\n", sizeof(wire_t));
	printf("module_t     | %zu\n", sizeof(module_t));
	printf("circuit_t    | %zu\n", sizeof(circuit_t));
	printf("token_t      | %zu\n", sizeof(token_t));
	printf("ast_stmt_t   | %zu\n", sizeof(ast_stmt_t));
	printf("ast_pin_t    | %zu\n", sizeof(ast_pin_t));
	printf("ast_module_t | %zu\n", sizeof(ast_module_t));
	printf("ast_wire_t   | %zu\n", sizeof(ast_wire_t));
	printf("ast_t        | %zu\n", sizeof(ast_t));
	printf("ast_parse_t  | %zu\n", sizeof(ast_parse_t));
	printf("gui_t        | %zu\n", sizeof(gui_t));
	printf("\n");
#endif

	Region scratch;
	region_init(&scratch);

	ast_parse_t p = { .region = &scratch, .stream = stdin};
	parse(&p);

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

	gui_t gui = { .ast = &p.ast};
	if (gui_setup(&gui)) goto cleanup;
	while (!glfwWindowShouldClose(gui.window))
		gui_step(&gui);

cleanup:
	emit(stdout, &p.ast);

	gui_stop(&gui);
	region_release(&scratch);

	return EXIT_SUCCESS;
}




