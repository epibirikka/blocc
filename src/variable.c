#include "variable.h"
#include <json-c/json_object.h>
#include <json-c/json_types.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Variable blocc_variable_new(char* name)
{
	Variable var;
	var.state = VARIABLE_EMPTY_STATE;
	var.name = name;

	return var;
}

void blocc_variable_set_json(Variable* variable, json_object* node_data)
{
	if (variable == NULL)
	{
		printf("[safeguard] attempted to parse write NULL variable\n");
		return;
	}

	switch (json_object_get_type(node_data))
	{
		case json_type_string:
		{
			char* str = (char*)json_object_get_string(node_data);

			if (!strcmp(str, "false") || !strcmp(str, "true"))
			{
				variable->state = VARIABLE_BOOLEAN_STATE;
				variable->data.boolean_data = !strcmp(str, "true");
			}
			else
			{
				variable->state = VARIABLE_STRING_STATE;
				variable->data.string_data = str;
				variable->string_length = strlen(str);
			}

			break;
		}
		case json_type_int:
		{
			variable->state = VARIABLE_NUMBER_STATE;
			variable->data.number_data = (double)json_object_get_int(node_data);
			break;
		}
		case json_type_double:
		{
			variable->state = VARIABLE_NUMBER_STATE;
			variable->data.number_data = json_object_get_double(node_data);
			break;
		}
		default:
		{
			break;
		}
	}
}

void blocc_variable_set_number(Variable* variable, long double number)
{
	variable->state = VARIABLE_NUMBER_STATE;
	variable->data.number_data = number;
}

void blocc_variable_set_string(Variable* variable, char* string)
{
	variable->string_length = strlen(string);
	variable->state = variable->string_length <= 0 ? VARIABLE_EMPTY_STATE : VARIABLE_STRING_STATE;
	variable->data.string_data = string;
}

void blocc_variable_set_boolean(Variable* variable, bool val)
{
	variable->state = VARIABLE_BOOLEAN_STATE;
	variable->data.boolean_data = val;
}

// INTERNAL
char* blocc_variable_get_string_anyway(Variable* variable, bool state_dependent)
{
	return (!state_dependent || variable->state == VARIABLE_STRING_STATE) ? variable->data.string_data: NULL;
}

void blocc_variable_get_string(Variable* variable, char* ret_char, int size)
{
	switch (variable->state)
	{
		case VARIABLE_NUMBER_STATE:
		{
			if (fmod(variable->data.number_data, 1.0) == 0.0)
				snprintf(ret_char, size, "%ld", (long)variable->data.number_data);
			else
				snprintf(ret_char, size, "%Lf", variable->data.number_data);

			break;
		}
		case VARIABLE_STRING_STATE:
			strncpy(ret_char, variable->data.string_data, size);
			break;
		case VARIABLE_BOOLEAN_STATE:
			snprintf(ret_char, size, "%s", variable->data.boolean_data ? "true" : "false");
			break;
		default:
			snprintf(ret_char, size, "");
	}
}

long double blocc_variable_get_number(Variable* variable)
{
	switch (variable->state)
	{
		case VARIABLE_NUMBER_STATE:
			return variable->data.number_data;
		case VARIABLE_BOOLEAN_STATE:
			return (long double)variable->data.boolean_data;
		default:
			return 0;
	}
}

bool blocc_variable_get_boolean(Variable* variable)
{
	return (variable != NULL && variable->state == VARIABLE_BOOLEAN_STATE) && variable->data.boolean_data;
}

Variable* blocc_variable_get_variable(Variable* variable)
{
	return (variable != NULL && variable->state == VARIABLE_VARIABLEPOINTER_STATE) ? variable->variable_pointer : NULL;
}

void blocc_variable_guess_char_type(char *string, VariableData *ret_variable_data, enum VariableState *ret_variable_state)
{
}


List* blocc_list_new(char* name)
{
	List* list = malloc(sizeof(List));
	list->name = name;
	list->length = 0;

	return list;
}

void blocc_list_append(List* list, Variable* new_item)
{
	if (list->length >= MAX_LIST_LENGTH)
	{
		return;
	}

	Variable* uninit_var = &list->values[list->length];
	uninit_var->state = new_item->state;
	uninit_var->data = new_item->data;

	list->length++;
}

