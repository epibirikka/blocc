#include "interpreter.h"

struct {
	enum BlockInputType input_type;

	Variable* input_data;
	struct Block* block_ref;
} BlockInput_struct;

struct {
	enum BloccOpcode opcode;
	char *link_id;

	int fields_size;
	int inputs_size;

	Variable* fields;
	BlockInput* inputs;
} Block_struct;

typedef struct {
	Block* sequence;
	int sequence_size;
} Script;
