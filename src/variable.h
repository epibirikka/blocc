#pragma once

#include "bool.h"
#include "json-c/json_object.h"

enum VariableState
{
	VARIABLE_EMPTY_STATE,
	VARIABLE_BOOLEAN_STATE,
	VARIABLE_NUMBER_STATE,
	VARIABLE_STRING_STATE,

	// blocc system internal
	VARIABLE_VARIABLEPOINTER_STATE,
	VARIABLE_BLOCKPOINTER_STATE,
};

struct Variable;
typedef struct Variable Variable;

typedef union VariableData
{
	long double number_data;
	int boolean_data;
} VariableData;

struct Variable
{
	char* id;
	char* name;
	Variable* variable_pointer;
	enum VariableState state;
	VariableData data;

	char* string_data;
	long string_length;
};

void blocc_variable_init(Variable* variable);
Variable blocc_variable_new(char* name);
void blocc_variable_set_json(Variable* variable, json_object* node_data);
void blocc_variable_set_number(Variable* variable, long double number);
void blocc_variable_set_boolean(Variable* variable, bool val);
void blocc_variable_set_string(Variable* variable, char* string);
void blocc_variable_copy_data(Variable* source_var, Variable* dest_var);

void blocc_variable_get_string(Variable* variable, char* ret_char, long size);
char* blocc_variable_get_string_anyway(Variable* variable, bool state_dependent);
long double blocc_variable_get_number(Variable* variable);
bool blocc_variable_get_boolean(Variable* variable);
Variable* blocc_variable_get_variable(Variable* variable);

long blocc_variable_recommend_size(Variable* variable);

#define MAX_LIST_LENGTH 200000

typedef struct
{
	int length;
	char *name;
	Variable values[MAX_LIST_LENGTH];
} List;

List* blocc_list_new(char* name);
void blocc_list_append(List* list, Variable* new_item);
