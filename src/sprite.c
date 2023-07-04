
#include "sprite.h"
#include "misc.h"
#include "variable.h"
#include <json-c/json_object.h>

#include <json-c/json_types.h>
#include <json-c/linkhash.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

enum VariableState blocc_json_variable_data_state(json_object* variable_value)
{
	enum json_type type = json_object_get_type(variable_value);

	switch (type)
	{
		case json_type_string:
		{
			char* str = (char*) json_object_get_string(variable_value);
			return ((strcmp(str, "true") == 0) || (strcmp(str, "false") == 0)) ? VARIABLE_BOOLEAN_STATE : VARIABLE_STRING_STATE;
		}
		case json_type_boolean:
		{
			// maybe? i'm not sure if it's stored as "boolean"
			return VARIABLE_BOOLEAN_STATE;
		}
		case json_type_double:
		{
			return VARIABLE_NUMBER_STATE;
		}
		default:
		{
			return VARIABLE_EMPTY_STATE;
		}
	}
}

void loop_over_variable_types(Sprite* sprite, char* id_name, json_object* variable_data)
{
	if (json_object_get_type(variable_data) != json_type_array || json_object_array_length(variable_data) != 2)
	{
		printf("not a valid variable type for variable key: %s %s\n", id_name, json_object_to_json_string_ext(variable_data, JSON_C_TO_STRING_PLAIN));
		return;
	}

	char* actual_name = (char*)json_object_get_string(json_object_array_get_idx(variable_data, 0));
	json_object* data = json_object_array_get_idx(variable_data, 1);

	if (json_object_get_type(data) == json_type_array)
	{
		// list
		List* list = blocc_list_new(actual_name);

		printf("%s\n", json_object_to_json_string(data));

		for (int i=0; i<min(json_object_array_length(data), MAX_LIST_LENGTH); ++i)
		{
			blocc_variable_set_json(blocc_list_append(list), json_object_array_get_idx(data, i));
		}

		printf("%d\n", list->length);

		for (int i=0; i<list->length; ++i)
		{
			printf("%d %f\n", list->values[i]->state, blocc_variable_get_number(list->values[i]));
		}

		sprite->lists[sprite->__parse_variable_assign_index] = *list;
	}
	else
	{
		// variable;
		Variable* var = blocc_variable_new(actual_name);
		blocc_variable_set_json(var, data);

		sprite->variables[sprite->__parse_variable_assign_index] = *var;
	}

	sprite->__parse_variable_assign_index++;
}

Sprite* sprite_json_parse(json_object* sprite_node_point)
{
	Sprite* s = malloc(sizeof(Sprite));
	s->x = 0;
	s->y = 0;
	s->size = 100;
	s->visible = TRUE;
	s->volume = 100;
	s->direction = 0;
	s->layer = 0;
	s->draggable = FALSE;
	s->name = "unknown";
	s->costume_index = 0;

	s->failed = FALSE;
	s->rotation_style = ROTATE_ALL_AROUND;

	s->stage = (bool)json_object_get_boolean(json_object_object_get(sprite_node_point, "isStage"));
	s->name = (char*)json_object_get_string(json_object_object_get(sprite_node_point, "name"));

	s->variable_size = 0;
	s->list_size = 0;

	if (s->stage)
	{
	}
	else
	{
		char* rotationStyleText = (char*)json_object_get_string(json_object_object_get(sprite_node_point, "rotationStyle"));

		if (strcmp(rotationStyleText, "all around") == 0)
			s->rotation_style = ROTATE_ALL_AROUND;
		// if (strcmp(rotationStyleText, "all around") == 0)
		// if (strcmp(rotationStyleText, "all around") == 0)
		else
			s->rotation_style = ROTATE_NONE;
	}

	json_object* variables_node = json_object_object_get(sprite_node_point, "variables");
	json_object* lists_node = json_object_object_get(sprite_node_point, "lists");

	// s->variables = malloc(sizeof(s->variable_size) * s->variable_size);

	// at least not all if someone tried to do some json trickery :P
	json_object_object_foreach(variables_node, _k, _v) s->variable_size++;
	json_object_object_foreach(lists_node, _k2, _v2) s->list_size++;

	s->variables = (Variable*)malloc(sizeof(Variable) * s->variable_size);
	s->lists = (List*)malloc(sizeof(List) * s->variable_size);

	s->__parse_variable_assign_index = 0;
	json_object_object_foreach(variables_node, key, val)
		loop_over_variable_types(s, key, val);

	s->__parse_variable_assign_index = 0;
	json_object_object_foreach(lists_node, key2, val2)
		loop_over_variable_types(s, key2, val2);


	printf("initalized sprite %s ()\n", s->name);

	return s;
}
