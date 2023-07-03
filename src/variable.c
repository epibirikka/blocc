#include "variable.h"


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
