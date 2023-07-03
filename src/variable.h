#pragma once

typedef struct
{
	char* name;

	union
	{
		char* string_data;
		float number_data;
		int boolean_data;
	} data;
} Variable;
