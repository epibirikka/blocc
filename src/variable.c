#include "variable.h"
#include <json-c/json_object.h>
#include <json-c/json_types.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void blocc_variable_init(Variable* variable)
{
	if (variable == NULL) return;

	variable->string_length = 0;
	variable->string_data = NULL;
	variable->data.boolean_data = FALSE;
	variable->data.number_data = 0;
	variable->state = VARIABLE_EMPTY_STATE;
}

Variable blocc_variable_new(char* name)
{
	Variable var;
	var.name = name;
	blocc_variable_init(&var);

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
				blocc_variable_set_string(variable, str);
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

	if (variable->string_data != NULL)
	{
		printf("%p %s\n", variable->string_data, variable->string_data);
		free(variable->string_data);
	}

	variable->string_data = malloc(sizeof(char) * (variable->string_length+1));
	memset(variable->string_data, 0, variable->string_length+1);

	strncpy(variable->string_data, string, variable->string_length);

	// variable->string_data = string;
	// suck that
}

void blocc_variable_copy_data(Variable* source_var, Variable* dest_var)
{
	if (source_var->string_data == NULL)
		source_var->string_data = NULL;
	else
		blocc_variable_set_string(dest_var, source_var->string_data);

	dest_var->state = source_var->state;
	dest_var->data = source_var->data;
}

void blocc_variable_set_boolean(Variable* variable, bool val)
{
	variable->state = VARIABLE_BOOLEAN_STATE;
	variable->data.boolean_data = val;
}

// INTERNAL
char* blocc_variable_get_string_anyway(Variable* variable, bool state_dependent)
{
	return (!state_dependent || variable->state == VARIABLE_STRING_STATE) ? variable->string_data: NULL;
}

long blocc_variable_recommend_size(Variable* variable)
{
	return variable->state == VARIABLE_STRING_STATE ? variable->string_length : 100;
}

void blocc_variable_get_string(Variable* variable, char* ret_char, long size)
{
	if (ret_char == NULL)
		return;

	memset(ret_char, 0, size);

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
			strncat(ret_char, variable->string_data, size);
			break;
		case VARIABLE_BOOLEAN_STATE:
			snprintf(ret_char, size, "%s", variable->data.boolean_data ? "true" : "false");
			break;
		case VARIABLE_VARIABLEPOINTER_STATE:
		{
			Variable* var_ref = variable->variable_pointer;

			if (var_ref == NULL)
			{
				snprintf(ret_char, size, "(null variable)");
				break;
			}

			long l_size = blocc_variable_recommend_size(variable);
			unsigned char* get = malloc(sizeof(char) * l_size);
			memset(get, 0, l_size * sizeof(char));

			blocc_variable_get_string(var_ref, (char*)get, l_size); // depth???
			snprintf(ret_char, size, "%s", get);

			free(get);
			break;
		}
		case VARIABLE_EMPTY_STATE:
			snprintf(ret_char, size, "(empty)");
		default:
			snprintf(ret_char, size, "");
	}
}

long double blocc_variable_get_number(Variable* variable)
{
	if (variable == NULL)
		return 0;

	switch (variable->state)
	{
		case VARIABLE_NUMBER_STATE:
			return variable->data.number_data;
		case VARIABLE_BOOLEAN_STATE:
			return (long double)variable->data.boolean_data;
		case VARIABLE_STRING_STATE:
			if (variable->string_data == NULL || variable->string_length <= 0)
				return 0;

			long double ret = 0;

			sscanf(variable->string_data, "%Lf", &ret);

			return ret;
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

bool blocc_variable_compare(Variable* a, Variable* b)
{
	if (a == NULL) return FALSE;
	if (b == NULL) return FALSE;

	if (a->state == VARIABLE_STRING_STATE || b->state == VARIABLE_STRING_STATE)
	{
		// TODO: unicode dang support for both variables in their strings

		char* a_lower = malloc(sizeof(char) * (a->string_length + 1));
		memset(a_lower, 0, a->string_length+1);

		char* b_lower = malloc(sizeof(char) * (b->string_length + 1));
		memset(b_lower, 0, b->string_length+1);

		blocc_variable_get_string(a, a_lower, a->string_length);
		blocc_variable_get_string(b, b_lower, b->string_length);

		free(a_lower);
		free(b_lower);
	}
	else
	{
		return blocc_variable_get_number(a) == blocc_variable_get_number(b);
	}


	return FALSE;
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

