#pragma once

#include "bool.h"
#include "data.h"
#include "variable.h"

#include <GLFW/glfw3.h>

typedef struct Sprite Sprite;

typedef struct
{
	GLFWwindow* window;
	char* username;
	double timer;
	double delta;

	double project_mouse_x;
	double project_mouse_y;
} ThreadRelate;

enum BlockInputType
{
	BLOCKINPUT_EXPRESSION,
	BLOCKINPUT_SUBSTACK,
	BLOCKINPUT_STATIC
};

typedef struct
{
	/* field data (parse time)*/

	// motion_pointtowardsmenu
	// sensing_distancetomenu
	enum BloccSpriteType sprite_type;

	// broadcast type blocks
	int broadcast_index;
	
	// sensing_keyoptions
	char* keyoption;

	// variable type blocks
	Variable* set_variable;
	char* set_variable_id;

	char* set_costume_name;
	
	/* behavior data (runtime)*/
	
	// glide_toxy
	double origin_x;
	double origin_y;
	double stop_x;
	double stop_y;

	// control_waitsecs
	double wait_current;
	double wait_target;
	bool wait_reactivate;

} BlockData;

typedef struct Block Block;
typedef struct BlockInput BlockInput;
typedef struct BlockField BlockField;
typedef struct ExpressionSequence ExpressionSequence;
typedef struct ScriptPath ScriptPath;

struct ScriptPath {
	Block** sequence;
	int sequence_size;
	Block* start;
};

struct BlockInput {
	enum BlockInputType input_type;

	Variable input_data;
	Variable exp_data; // thread.c start_expression
	Block* block_ref;
	ScriptPath* path_ref;
	json_object* debug;
	ExpressionSequence* expression;
};


struct Block {
	enum BloccOpcode opcode;
	enum BloccShape shape;

	// ast stuff
	char *parent_id;
	char *next_id;
	char *link_id;

	Block* next;
	Block* parent;
	//

	int fields_size;
	int inputs_size;
	ExpressionSequence* input_expressions;

	BlockInput* inputs;
	BlockInput* parent_input; // input's parent as input

	BlockData specific;
};

struct ExpressionSequence
{
	Block** sequence;
	int sequence_size;
};

#define THREAD_DEPTH_LIMIT 1000

typedef struct {
	ScriptPath* origin_stack[THREAD_DEPTH_LIMIT];
	int origin_stack_index[THREAD_DEPTH_LIMIT];
	int stack_current;
	ScriptPath* path;
	bool retired; // reached end of path
	long read_index; // most projects wouldn't be able to stand this much blocks, so overkill?
					 
	ThreadRelate* relate;
	bool faststep;
} Thread;
