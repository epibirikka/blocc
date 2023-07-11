#pragma once

#include "data.h"
#include "variable.h"

enum BlockInputType
{
	BLOCKINPUT_EXPRESSION,
	BLOCKINPUT_STATIC
};

typedef struct Block_struct Block;
typedef struct Block_inputstruct BlockInput;

