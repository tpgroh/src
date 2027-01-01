#ifndef CIRI_CIRI_H
#define CIRI_CIRI_H

#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <sys/queue.h>
#include <stdlib.h>

#define MODULE_NAME_LEN 16

#include "nk.h"
#include "forge.h"

#define PANEL_WIDTH			230.0f
#define MOD_WIDTH			150
#define MOD_HEIGHT			100
#define WINDOW_TITLE			"Circuit Simulator"
#define WINDOW_WIDTH			800
#define WINDOW_HEIGHT			600
#define COLOR_NODE_FILL			nk_color_cf(nk_rgb(60, 90, 140))
#define COLOR_NODE_BORDER		nk_color_cf(nk_rgb(150, 180, 230))
#define COLOR_NODE_BORDER_SELECTED	nk_color_cf(nk_rgb(255, 200, 80))
#define COLOR_WIRE			nk_color_cf(nk_rgb(110, 210, 130))
#define GUI_SWAP_INTERVAL		1


typedef struct wire_t {
	uint32_t src;
	uint32_t dst;
	uint32_t mask;
	uint8_t  shift;
} wire_t;

typedef struct module_t module_t;
typedef void (*module_eval_fn)(module_t *);
struct module_t {
	uint32_t       in;                    //< state of input pins
	uint32_t       out;                   //< state of output pins
	uint32_t       first_wire;            //< id of first outgoing wire
	uint8_t        num_in;                //< number of input pins
	uint8_t        num_out;               //< number of output pins
	uint8_t        num_wires;             //< number of outgoing wires
	char           name[MODULE_NAME_LEN]; //< name
	module_eval_fn eval;                  //< eval function
};

typedef struct circuit_t {
	module_t  in;
	module_t  out;
	wire_t   *wires;
	module_t *modules;
	uint32_t  num_wires;
	uint32_t  num_modules;
} circuit_t;

typedef struct token_t {
	union {
		uint8_t  num;
		char    *id;
	};
	enum : uint8_t {
		TOK_LBR = 1,
		TOK_RBR, 
		TOK_IDN,
		TOK_NUM,
		TOK_SEM,
		TOK_ASN,
		TOK_DOT,
		TOK_MIN,
		TOK_EOF
	} kind;
} token_t;

typedef struct ast_node_t {
	SIMPLEQ_ENTRY(ast_node_t) entry;
	enum {
		AST_MOD = 1,
		AST_WIR,
		AST_STM,
	} kind;
} ast_node_t;

typedef struct ast_stmt_t ast_stmt_t;
typedef struct ast_pin_t {
	char             *instance;
	const ast_stmt_t *opt_stmt;
	uint8_t           range_start;
	uint8_t           range_end;
} ast_pin_t;

typedef SIMPLEQ_HEAD(ast_queue_t, ast_node_t) ast_queue_t;

typedef struct ast_module_t {
	ast_node_t   head;
	char        *name;
	ast_queue_t  circuit;   //< the circuit of this module
	size_t num_sub_modules; //< count of actual modules in the circuit
} ast_module_t;

typedef struct ast_wire_t {
	ast_node_t head;
	ast_pin_t  src;
	ast_pin_t  dst;
} ast_wire_t;

struct ast_stmt_t {
	ast_node_t       head;
	char            *instance;
	char            *module_name;
	ast_module_t    *opt_module;
	uint8_t          num_pins;
	struct nk_vec2   gui_pos;
	struct nk_colorf gui_color;
	ast_pin_t        pins[];
};

typedef struct ast_t {
	ast_queue_t modules;
	ast_module_t module;
} ast_t;

typedef struct ast_parse_t {
	Region        *region;      //< region to use for allocations
	FILE          *stream;      //< stream to lex from
	ast_module_t  *cur_module;  //< current module
	ast_pin_t     *cur_pin;     //< current pin
	token_t        tok;         //< current token
	ast_t          ast;
} ast_parse_t;


typedef struct gui_t {
	GLFWwindow         *window;
	struct nk_context  *ctx;
	const ast_module_t *cur_module;
	ast_node_t         *selected_node;
	const ast_t        *ast;
	struct nk_vec2      view;
	float               zoom;
	int                 width;
	int                 height;
	double              last_time;
	float               frame_time;
	bool                reload;
	struct nk_colorf    color_node_border;
	struct nk_colorf    color_node_border_selected;
	struct nk_colorf    color_wire;
	struct nk_user_font node_font;
} gui_t;

wire_t *circuit_get_wire (circuit_t *circuit, uint32_t id);
module_t *circuit_get_module (circuit_t *circuit, uint32_t id);
int parse (ast_parse_t *p);
int gui_setup (gui_t *gui);
void gui_step (gui_t *gui);
void gui_stop(gui_t *gui);

#define die(...) do { \
	error(__VA_ARGS__); \
	exit(1); \
} while (0)

#endif
