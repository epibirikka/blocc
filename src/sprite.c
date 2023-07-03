
#include "sprite.h"
#include <json-c/json_object.h>
#include <json-c/json_types.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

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

	s->variable_size = json_object_array_length(variables_node);

	s->variables = malloc(sizeof(s->variable_size) * s->variable_size);


	enum json_type _type;

	json_object_object_foreach(variables_node, key, val)
	{
		if (json_object_get_type(val) != json_type_array || json_object_array_length(val) != 2)
		{
			continue;
		}
	}

	printf("initalized sprite %s ()\n", s->name);

	return s;
}
