#include "project.h"
#include "bool.h"
#include "code.h"
#include "sprite.h"
#include <json-c/json_object.h>
#include <json-c/json_tokener.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <string.h>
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
			Sprite* sprite = project->sprites[i];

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

void blocc_project_parse(BloccReader* reader, Project *edit_p)
{
	if (reader == NULL)
	{
		fprintf(stderr, "reader null\n");
		return;
	}

	if (edit_p == NULL)
	{
		fprintf(stderr, "edit_p null\n");
		return;
	}

	edit_p->threads = malloc(sizeof(Thread) * THREAD_LIMIT);

	for (int i=0; i<THREAD_LIMIT; ++i)
	{
		Thread* thread = &edit_p->threads[i];

		thread->origin_stack = TRUE;
		thread->retired = TRUE;
	}

	edit_p->failed = TRUE;

	blocc_project_set_framerate(edit_p, 30);

	edit_p->username = "unknown";
	edit_p->width = 480;
	edit_p->height = 360;
	edit_p->sprite_size = 0;
	edit_p->stage = NULL;


	if (reader->json_contents == NULL)
	{
		perror("reader->json_contents null");
		return;
	}

	struct json_object *parser = json_tokener_parse(reader->json_contents);

	if (parser == NULL)
	{
		perror("failed to parse json");
		return;
	}

	json_object* targets = json_object_object_get(parser, "targets");

	edit_p->sprite_size = json_object_array_length(targets);
	
	if (edit_p->sprite_size <= 0)
	{
		perror("p->sprite_size none");
		return;
	}

	edit_p->sprites = malloc(sizeof(Sprite) * edit_p->sprite_size);

	int sprite_assign_i=0;

	for (int i=0; i<json_object_array_length(targets); ++i)
	{
		json_object *sprite_node = json_object_array_get_idx(targets, i);
		Sprite* n_sprite = sprite_json_parse(edit_p, sprite_node, reader);

		edit_p->sprites[sprite_assign_i++] = n_sprite;
	}

	for (int i=0; i<edit_p->sprite_size; ++i)
		blocc_project_link_variable_reporters(edit_p, edit_p->sprites[i]);

	edit_p->failed = FALSE;
}

void local_variable_id()
{
}

bool blocc_project_local_variable_id(Project* project, Sprite* sprite, char* id, Variable** ret_variable)
{
	if (project == NULL)
	{
		fprintf(stderr, "project NULL\n");
		return FALSE;
	}

	if (ret_variable == NULL)
	{
		fprintf(stderr, "ret_variable NULL\n");
		return FALSE;
	}

	for (int i=0; i<project->sprite_size; ++i)
	{
		Sprite* sprite = project->sprites[i];

		if (sprite == NULL)
		{
			continue;
		}

		for (int j=0; j<sprite->variables_size; ++j)
		{
			Variable* variable = &sprite->variables[j];

			if (variable == NULL || strcmp(variable->id, id))
			{
				continue;
			}

			(*ret_variable) = variable;
			return sprite->stage;
		}
	}

	return FALSE;
}
