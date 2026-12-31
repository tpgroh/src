#include <stdio.h>
#include <GLFW/glfw3.h>

#include "nk.h"
#include "ciri.h"

typedef struct view_t {
    float x, y;
} view_t;

static void draw_circuit(struct nk_context *ctx, view_t *view, int w, int h) {
    nk_style_push_vec2(ctx, &ctx->style.window.padding, nk_vec2(0, 0));

    if (nk_begin(ctx, "circuit", nk_rect(0, 0, (float)w, (float)h),
                 NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_BACKGROUND)) {
        struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);
        const struct nk_input *in = &ctx->input;

        if (nk_window_is_hovered(ctx) && nk_input_is_mouse_down(in, NK_BUTTON_LEFT)) {
            view->x -= in->mouse.delta.x;
            view->y -= in->mouse.delta.y;
        }

        struct nk_rect r = nk_rect(100 - view->x, 100 - view->y, 160, 100);
        nk_fill_rect(canvas, r, 4, nk_rgb(60, 90, 140));
        nk_stroke_rect(canvas, r, 4, 2, nk_rgb(150, 180, 230));
    }
    nk_end(ctx);

    nk_style_pop_vec2(ctx);
}

int main(void) {
    if (!glfwInit()) {
        fprintf(stderr, "failed to init GLFW\n");
        return 1;
    }

    GLFWwindow *win = glfwCreateWindow(800, 600, "Circuit Simulator", NULL, NULL);
    if (!win) {
        fprintf(stderr, "failed to create window\n");
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(win);
    glfwSwapInterval(1);

	struct nk_context *ctx = nk_glfw3_init(win, NK_GLFW3_INSTALL_CALLBACKS);
	struct nk_font_atlas *atlas;
	nk_glfw3_font_stash_begin(&atlas);
	nk_glfw3_font_stash_end();

	view_t view = {0};

    while (!glfwWindowShouldClose(win)) {
        glfwPollEvents();

	nk_glfw3_new_frame();

	int win_w, win_h;
	glfwGetWindowSize(win, &win_w, &win_h);
	draw_circuit(ctx, &view, win_w, win_h);

        int w, h;
        glfwGetFramebufferSize(win, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(0.10f, 0.11f, 0.13f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

 	nk_glfw3_render(NK_ANTI_ALIASING_ON);

        glfwSwapBuffers(win);
    }

	nk_glfw3_shutdown();

    glfwDestroyWindow(win);
    glfwTerminate();
    return 0;
}
