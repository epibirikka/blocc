#pragma once

#define MAX_VARIABLE_LIMIT 10000

#include "variable.h"

typedef struct {
	float x;
	float y;

	int variableSize;
	Variable variables[MAX_VARIABLE_LIMIT];
} Sprite;
