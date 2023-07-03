#pragma once

#include "bool.h"

enum VariableState
{
	VARIABLE_STRING_STATE,
	VARIABLE_NUMBER_STATE,
	VARIABLE_BOOLEAN_STATE,
	VARIABLE_EMPTY_STATE
};

typedef struct
{
	char* name;
	enum VariableState state;

	union
	{
		char* string_data;
		long double number_data;
		int boolean_data;
	} data;
} Variable;

Variable blocc_variable_new();
void blocc_variable_set(Variable* variable, enum VariableState state, void* data);

char* blocc_variable_get_string(Variable* variable);
double blocc_variable_get_number(Variable* variable);
bool blocc_variable_get_boolean(Variable* variable);

#define MAX_LIST_LENGTH 200000

typedef struct
{
	char *name;
	Variable values[MAX_LIST_LENGTH];
} List;
