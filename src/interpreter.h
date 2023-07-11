#pragma once

#include "data.h"
#include "variable.h"

enum BlockInputType
{
	BLOCKINPUT_EXPRESSION,
	BLOCKINPUT_STATIC
};

struct Block;

typedef struct {
	enum BlockInputType input_type;

	Variable* input_data;
	struct Block* block_ref;
} BlockInput;

typedef struct {
	enum BloccOpcode opcode;
	char *link_id;

	int fields_size;
	int inputs_size;

	Variable* fields;
	BlockInput* inputs;
} Block;

typedef struct {
	Block* sequence;
	int sequence_size;
} Script;
