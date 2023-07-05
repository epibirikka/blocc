#include "project.h"
#include "bool.h"
#include <json-c/json_object.h>
#include <json-c/json_tokener.h>
#include <stdio.h>
#include <stdlib.h>

#include <time.h>

#include <GLFW/glfw3.h>

void blocc_project_init(Project* project)
{
	project->__measure_start_time = glfwGetTime();
}

void blocc_project_run_tick(Project* project)
{
	double current_time = glfwGetTime();
	double project_current_time = current_time - project->__measure_start_time;
}

Project* blocc_project_parse(BloccReader* reader)
{
	Project* p = malloc(sizeof(Project));
	p->sprite_size = 0;

	if (reader->json_contents == NULL)
	{
		perror("reader->json_contents null");
		return NULL;
	}

	struct json_object *parser = json_tokener_parse(reader->json_contents);

	if (parser == NULL)
	{
		perror("failed to parse");
		return NULL;
	}

	json_object* targets = json_object_object_get(parser, "targets");

	p->sprite_size = json_object_array_length(targets);
	
	if (p->sprite_size <= 0)
	{
		perror("p->sprite_size none");
		return NULL;
	}

	p->sprites = malloc(sizeof(Sprite) * p->sprite_size);

	for (int i=0; i<json_object_array_length(targets); ++i)
	{
		json_object *sprite_node = json_object_array_get_idx(targets, i);
		p->sprites[i] = *sprite_json_parse(sprite_node, reader);
	}

	return p;
}
