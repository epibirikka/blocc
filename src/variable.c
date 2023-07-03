#include "variable.h"
#include <stdint.h>

Variable blocc_variable_new()
{
	Variable var = {};
	var.state = VARIABLE_EMPTY_STATE;
	var.name = "unknown";

	return var;
}

// lolz
void blocc_variable_set(Variable* variable, enum VariableState state, void* data)
{
	variable->state = state;
	
	// you gotta be careful!
	switch (state)
	{
		case VARIABLE_STRING_STATE:
			// ohohohoho
			variable->data.string_data = (char*)data;
		case VARIABLE_NUMBER_STATE:
			variable->data.number_data = *(long double*)data;
		case VARIABLE_BOOLEAN_STATE:
			variable->data.boolean_data = (bool)((intptr_t)data == 0);
		default:
			break;
	}
}

char* blocc_variable_get_string(Variable* variable)
{
	return variable->state == VARIABLE_STRING_STATE ? variable->data.string_data : "";
}

double blocc_variable_get_number(Variable* variable)
{
	return variable->state == VARIABLE_NUMBER_STATE ? variable->data.number_data : 0;
}

bool blocc_variable_get_boolean(Variable* variable)
{
	return variable->state == VARIABLE_BOOLEAN_STATE && variable->data.boolean_data;
}
