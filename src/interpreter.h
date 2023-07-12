#pragma once

#include "data.h"
#include "variable.h"

enum BlockInputType
{
	BLOCKINPUT_EXPRESSION,
	BLOCKINPUT_STATIC
};

typedef struct Block Block;
typedef struct BlockInput BlockInput;

struct BlockInput {
	enum BlockInputType input_type;

	Variable* input_data;
	Block* block_ref;
	json_object* debug;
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

	Variable* fields;
	BlockInput* inputs;
};

typedef struct {
	Block* sequence;
	int sequence_size;
} Script;

typedef struct
{
	Block* sequence;
	int sequence_size;
	Variable* current_data;
} ExpressionSequence;
