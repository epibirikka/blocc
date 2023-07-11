#include "project.h"
#include "bool.h"
#include "code.h"
#include <json-c/json_object.h>
#include <json-c/json_tokener.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <time.h>

#include <GLFW/glfw3.h>

void blocc_project_init(Project* project)
{
	project->__measure_start_time = glfwGetTime();
	project->__measure_tick_time = project->__measure_start_time;
	project->__interval_update_tick = 0;
}

void blocc_project_run_tick(Project* project)
{
	double current_time = glfwGetTime();
	double project_current_time = current_time - project->__measure_start_time;
	double delta_time = current_time - project->__measure_tick_time;

	if (project->__interval_update_tick <= 0)
	{
		for (int i=0; i<project->sprite_size; ++i)
		{
			Sprite* sprite = &project->sprites[i];

			if (sprite == NULL)
			{
				continue;
			}

			blocc_project_update_sprite(project, sprite);
		}

		project->__interval_update_tick = project->framerate_interval;
	}
	else
	{
		project->__interval_update_tick -= delta_time;
	}

	project->__measure_tick_time = current_time;
}

void blocc_project_set_framerate(Project* project, int fps)
{
	project->framerate_interval = 1.0 / (float)fps;
}

Project* blocc_project_parse(BloccReader* reader)
{
	Project* p = malloc(sizeof(Project));
	blocc_project_set_framerate(p, 30);

	p->username = "unknown";
	p->width = 480;
	p->height = 360;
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
		p->sprites[i] = *sprite_json_parse(p, sprite_node, reader);
	}

	return p;
}
