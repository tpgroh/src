#include "ciri.h"

static void draw_text(gui_t *gui, struct nk_command_buffer *canvas, struct nk_rect r, const char *text, struct nk_colorf color)
{
	assert(gui);
	assert(canvas);
	assert(text);

	int len = (int) strlen(text);
	float w = gui->node_font.width(gui->node_font.userdata, gui->node_font.height, text, len);
	w = fminf(w + 1.0f, r.w);

	struct nk_rect t = nk_rect(r.x + (r.w - w) / 2, r.y + (r.h - gui->node_font.height) / 2,
	                           w, gui->node_font.height);
	nk_draw_text(canvas, t, text, len, &gui->node_font, nk_rgba(0, 0, 0, 0), nk_rgb_cf(color));
}

static void draw_wire(gui_t *gui, struct nk_command_buffer *canvas, struct nk_vec2 from, struct nk_vec2 to)
{
	from.x += MOD_WIDTH;
	from.y += (MOD_HEIGHT / 2);
	to.y   += (MOD_HEIGHT / 2);

	float ax = (from.x - gui->view.x) * gui->zoom;
	float ay = (from.y - gui->view.y) * gui->zoom;
	float bx = (to.x - gui->view.x) * gui->zoom;
	float by = (to.y - gui->view.y) * gui->zoom;

	float d = fmaxf(fabsf(bx - ax) * 0.5f, 30.0f * gui->zoom);

	nk_stroke_curve(canvas, ax, ay,
	                ax + d, ay,        /* control point 1 */
	                bx - d, by,        /* control point 2 */
	                bx, by,
	                fmaxf(10.0f * gui->zoom, 1.0f), nk_rgb_cf(gui->color_wire));
}

static void draw_leftpanel (gui_t *gui)
{
	assert(gui);

	if (nk_begin(gui->ctx, "Settings", nk_rect(0, 0, PANEL_WIDTH, gui->height), NK_WINDOW_BORDER | NK_WINDOW_TITLE)) {
		// fps and frame time
		nk_layout_row_dynamic(gui->ctx, 20, 2);
		nk_labelf(gui->ctx, NK_TEXT_LEFT, "%.0f fps", 1.0f / gui->frame_time);
		nk_labelf(gui->ctx, NK_TEXT_LEFT, "%.2f ms", gui->frame_time * 1000.0f);

		// circuit info
		nk_layout_row_dynamic(gui->ctx, 20, 2);
		nk_label(gui->ctx, "Modules", NK_TEXT_LEFT);
		nk_labelf(gui->ctx, NK_TEXT_LEFT, "%zu / %zu", gui->cur_module->num_sub_modules, gui->ast->module.num_sub_modules);

		// reload
		nk_layout_row_dynamic(gui->ctx, 25, 2);
		if (nk_button_label(gui->ctx, "Reload"))
			info("reload requested");
		if (nk_button_label(gui->ctx, "Save"))
			info("save requested");

		// module selection
		nk_layout_row_dynamic(gui->ctx, 20, 1);
		nk_label(gui->ctx, "Circuit", NK_TEXT_LEFT);
		nk_layout_row_dynamic(gui->ctx, 25, 1);
		assert(gui->cur_module);
		if (nk_combo_begin_label(gui->ctx, gui->cur_module->name, nk_vec2(nk_widget_width(gui->ctx), 300))) {
			nk_layout_row_dynamic(gui->ctx, 25, 1);

			// top level circuit
			if (nk_combo_item_label(gui->ctx, gui->ast->module.name, NK_TEXT_LEFT))
				gui->cur_module = &gui->ast->module;

			// all other modules
			const ast_node_t *node;
			SIMPLEQ_FOREACH(node, &gui->ast->modules, entry) {
				const ast_module_t *mod = (const ast_module_t *) node;
				if (nk_combo_item_label(gui->ctx, mod->name, NK_TEXT_LEFT))
					gui->cur_module = mod;
			}

			nk_combo_end(gui->ctx);
		}

		// node border and wire colors
		nk_layout_row_dynamic(gui->ctx, 20, 1);
		nk_label(gui->ctx, "border", NK_TEXT_LEFT);
		nk_layout_row_dynamic(gui->ctx, 25, 1);
		if (nk_combo_begin_color(gui->ctx, nk_rgb_cf(gui->color_node_border), nk_vec2(nk_widget_width(gui->ctx), 200))) {
			nk_layout_row_dynamic(gui->ctx, 150, 1);
			gui->color_node_border = nk_color_picker(gui->ctx, gui->color_node_border, NK_RGB);
			nk_combo_end(gui->ctx);
		}
		nk_layout_row_dynamic(gui->ctx, 20, 1);
		nk_label(gui->ctx, "border selected", NK_TEXT_LEFT);
		nk_layout_row_dynamic(gui->ctx, 25, 1);
		if (nk_combo_begin_color(gui->ctx, nk_rgb_cf(gui->color_node_border_selected), nk_vec2(nk_widget_width(gui->ctx), 200))) {
			nk_layout_row_dynamic(gui->ctx, 150, 1);
			gui->color_node_border_selected = nk_color_picker(gui->ctx, gui->color_node_border_selected, NK_RGB);
			nk_combo_end(gui->ctx);
		}
		nk_layout_row_dynamic(gui->ctx, 20, 1);
		nk_label(gui->ctx, "wire", NK_TEXT_LEFT);
		nk_layout_row_dynamic(gui->ctx, 25, 1);
		if (nk_combo_begin_color(gui->ctx, nk_rgb_cf(gui->color_wire), nk_vec2(nk_widget_width(gui->ctx), 200))) {
			nk_layout_row_dynamic(gui->ctx, 150, 1);
			gui->color_wire = nk_color_picker(gui->ctx, gui->color_wire, NK_RGB);
			nk_combo_end(gui->ctx);
		}

		// selected node settings
		if (gui->selected_node) {
			nk_layout_row_dynamic(gui->ctx, 8, 1);
			nk_spacing(gui->ctx, 1);

			switch (gui->selected_node->kind) {
			case AST_STM: {
				ast_stmt_t *stmt;
				stmt = (typeof(stmt)) gui->selected_node;
				nk_layout_row_dynamic(gui->ctx, 20, 1);
				nk_labelf(gui->ctx, NK_TEXT_LEFT, "module `%s`", stmt->module_name);
				nk_labelf(gui->ctx, NK_TEXT_LEFT, "pos (%.0f, %.0f)", stmt->gui_pos.x, stmt->gui_pos.y);

				// node fill color
				nk_layout_row_dynamic(gui->ctx, 20, 1);
				nk_label(gui->ctx, "fill color", NK_TEXT_LEFT);
				nk_layout_row_dynamic(gui->ctx, 25, 1);
				if (nk_combo_begin_color(gui->ctx, nk_rgb_cf(stmt->gui_color), nk_vec2(nk_widget_width(gui->ctx), 200))) {
					nk_layout_row_dynamic(gui->ctx, 150, 1);
					stmt->gui_color = nk_color_picker(gui->ctx, stmt->gui_color, NK_RGB);
					nk_combo_end(gui->ctx);
				}
				break;
			}
			default:
				// not supported
				nk_layout_row_dynamic(gui->ctx, 20, 1);
				nk_label(gui->ctx, "not supported node", NK_TEXT_LEFT);
			 break;
			}
		}
	}
	nk_end(gui->ctx);
}

static void draw_circuit (gui_t *gui)
{
	assert(gui);
		
	ast_node_t *selected_node = NULL;
	const struct nk_input *in = &gui->ctx->input;

	nk_style_push_vec2(gui->ctx, &gui->ctx->style.window.padding, nk_vec2(0, 0));

	if (nk_begin(gui->ctx, "Circuit", nk_rect(PANEL_WIDTH, 0, fmax((float) gui->width - PANEL_WIDTH, 0.0f), (float) gui->height), NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_BACKGROUND)) {
		// panning
		if (nk_window_is_hovered(gui->ctx)) {
			if (nk_input_is_mouse_down(in, NK_BUTTON_RIGHT)) {
				gui->view.x -= in->mouse.delta.x / gui->zoom;
				gui->view.y -= in->mouse.delta.y / gui->zoom;
			}
			float scroll = in->mouse.scroll_delta.y;
			if (scroll != 0.0f) {
				struct nk_vec2 m = in->mouse.pos;
				float old = gui->zoom;
				gui->zoom = fmin(fmaxf(old * powf(1.1f, scroll), 0.1f), 10.0f);
				gui->view.x += m.x / old - m.x / gui->zoom;
				gui->view.y += m.y / old - m.y / gui->zoom;
			}
		}

		// draw on canvas
		struct nk_command_buffer *canvas = nk_window_get_canvas(gui->ctx);
		ast_node_t *node;
		assert(gui->cur_module);
		SIMPLEQ_FOREACH(node, &gui->cur_module->circuit, entry) {
			switch (node->kind) {
			case AST_STM: {
				ast_stmt_t *stmt;
				stmt = (typeof(stmt)) node;

				// draw input wires
				for (uint8_t i = 0; i < stmt->num_pins; i++)
					if (stmt->pins[i].opt_stmt != NULL)
						draw_wire(gui, canvas, stmt->pins[i].opt_stmt->gui_pos, stmt->gui_pos);

				// draw module node
				struct nk_rect r = nk_rect(
					(stmt->gui_pos.x - gui->view.x) * gui->zoom,
					(stmt->gui_pos.y - gui->view.y) * gui->zoom,
					MOD_WIDTH * gui->zoom,
					MOD_HEIGHT * gui->zoom);
				nk_fill_rect(canvas, r, 4.0f * gui->zoom, nk_rgb_cf(stmt->gui_color));
				nk_stroke_rect(canvas, r, 4.0f * gui->zoom, 2.0f, gui->selected_node == node ? nk_rgb_cf(gui->color_node_border_selected) : nk_rgb_cf(gui->color_node_border));
				draw_text(gui, canvas, r, stmt->instance, node == selected_node ? gui->color_node_border_selected : gui->color_node_border);

				// was node just selected
				if (nk_input_is_mouse_pressed(in, NK_BUTTON_LEFT) && nk_input_is_mouse_hovering_rect(in, r))
					selected_node = node;
				break;
			}
			case AST_WIR: {
				break;
			}
			default: assert(0);
			}
		}
		
		// if we have not just pressed outside of a node we keep the selected node selected
		if (selected_node == NULL && !(nk_input_is_mouse_pressed(in, NK_BUTTON_LEFT) && nk_window_is_hovered(gui->ctx)))
			selected_node = gui->selected_node;

		// drag selected node
		if (nk_window_is_hovered(gui->ctx) && selected_node && selected_node->kind == AST_STM && nk_input_is_mouse_down(in, NK_BUTTON_LEFT)) {
			ast_stmt_t *stmt;
			stmt = (typeof(stmt)) selected_node;
			stmt->gui_pos.x += in->mouse.delta.x / gui->zoom;
			stmt->gui_pos.y += in->mouse.delta.y / gui->zoom;
		}
	}
	nk_end(gui->ctx);
	nk_style_pop_vec2(gui->ctx);

	gui->selected_node = selected_node;
}

int gui_setup (gui_t *gui)
{
	assert(gui);

	if (!glfwInit()) {
		error("failed to init GLFW");
		return 1;
	}

	gui->window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, WINDOW_TITLE, NULL, NULL);
	if (!gui->window) {
		error("failed to create window");
		glfwTerminate();
		return 1;
	}

	glfwMakeContextCurrent(gui->window);
	glfwSwapInterval(GUI_SWAP_INTERVAL);

	gui->ctx = nk_glfw3_init(gui->window, NK_GLFW3_INSTALL_CALLBACKS);

	gui->view.x = - PANEL_WIDTH -(WINDOW_WIDTH - PANEL_WIDTH - MOD_WIDTH)/2;
	gui->view.y = -(WINDOW_HEIGHT - MOD_HEIGHT)/2;
	gui->zoom = 1;
	gui->selected_node = NULL;
	gui->last_time = 0;
	gui->frame_time = 0;
	gui->color_node_border = COLOR_NODE_BORDER;
	gui->color_node_border_selected = COLOR_NODE_BORDER_SELECTED;
	gui->color_wire = COLOR_WIRE;
	gui->cur_module = &gui->ast->module;

	struct nk_font_atlas *atlas;
	nk_glfw3_font_stash_begin(&atlas);
	nk_glfw3_font_stash_end();

	return 0;
}

void gui_step (gui_t *gui)
{
	// frame time
	double now = glfwGetTime();
	float dt = (float) (now - gui->last_time);
	gui->last_time = now;
	gui->frame_time += (dt - gui->frame_time) * 0.05f;

	// user font
	gui->node_font = *gui->ctx->style.font;
	gui->node_font.height *= gui->zoom;

	// update
	glfwPollEvents();
	nk_glfw3_new_frame();
	glfwGetWindowSize(gui->window, &gui->width, &gui->height);

	draw_leftpanel(gui);
	draw_circuit(gui);
	
	int w, h;
	glfwGetFramebufferSize(gui->window, &w, &h);
	glViewport(0, 0, w, h);
	glClearColor(0.10f, 0.11f, 0.13f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);

	nk_glfw3_render(NK_ANTI_ALIASING_ON);

	glfwSwapBuffers(gui->window);
}

void gui_stop(gui_t *gui)
{
	nk_glfw3_shutdown();
	glfwDestroyWindow(gui->window);
	glfwTerminate();
}
