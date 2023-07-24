#include "project.h"
#include "bool.h"
#include "code.h"
#include "data.h"
#include "interpreter.h"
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
	if (project == NULL)
		return;

	project->__measure_start_time = glfwGetTime();
	project->__measure_tick_time = project->__measure_start_time;
	project->__interval_update_tick = 0;

	for (int i=0; i<project->sprite_size; ++i)
	{
		Sprite* sprite = project->sprites[i];

		if (sprite == NULL)
			continue;

		for (int j=0; j<sprite->paths_size; ++j)
		{
			ScriptPath* path = &sprite->paths[j];

			if (path == NULL || path->start == NULL || path->sequence_size <= 0)
			{
				continue;
			}

			if (path->start->opcode != OPCODE_EVENT_WHENFLAGCLICKED)
			{
				continue;
			}
			
			// printf("%p %s\n", path->start, debug_op(path->start->opcode));
			blocc_sprite_thread_start(sprite, path);
		}
	}
}

void blocc_project_run_tick(Project* project)
{
	if (project == NULL)
		return;

	double current_time = glfwGetTime();
	double project_current_time = current_time - project->__measure_start_time;
	double delta_time = current_time - project->__measure_tick_time;

	if (project->__interval_update_tick <= 0)
	{
		// thread relate stuff
		
		project->thread_relate.timer = current_time;
		project->thread_relate.delta = (delta_time) / project->framerate_interval;

		double mouse_xpos, mouse_ypos;
		glfwGetCursorPos(project->thread_relate.window, &mouse_xpos, &mouse_ypos);

		blocc_project_calculate_project_mouse(project, project->thread_relate.window, mouse_xpos, mouse_ypos, &project->thread_relate.project_mouse_x, &project->thread_relate.project_mouse_y);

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

void blocc_project_calculate_project_mouse(Project* project, GLFWwindow* window, double mouse_left, double mouse_top, double* ret_project_x, double* ret_project_y)
{
	if (project == NULL)
		return;
	if (window == NULL)
		return;

	int window_width, window_height;
	glfwGetWindowSize(window, &window_width, &window_height);

	double rel_x = (mouse_left - ((double)window_width * 0.5));
	double rel_y = (mouse_top - ((double)window_height * 0.5));

	double res_x = (rel_x / (double)window_width) * project->width;
	double res_y = (rel_y / (double)window_height) * project->height;

	(*ret_project_x) = res_x;
	(*ret_project_y) = res_y;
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

	edit_p->failed = TRUE;

	blocc_project_set_framerate(edit_p, 30);

	edit_p->username = "bloccuser";
	edit_p->width = 480;
	edit_p->height = 360;
	edit_p->sprite_size = 0;
	edit_p->stage = NULL;

	edit_p->thread_relate.username = edit_p->username;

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

		if (edit_p->stage == NULL && n_sprite->stage)
		{
			edit_p->stage = n_sprite;
		}
	}

	for (int i=0; i<edit_p->sprite_size; ++i)
		blocc_project_link_variable_reporters(edit_p, edit_p->sprites[i]);

	edit_p->failed = FALSE;
}

Variable* local_variable_id(Sprite* sprite, char* id)
{
	if (sprite == NULL)
	{
		fprintf(stderr, "local_variable_id -> sprite: null\n");
		return NULL;
	}

	for (int j=0; j<sprite->variables_size; ++j)
	{
		Variable* variable = &sprite->variables[j];

		if (variable == NULL || strcmp(variable->id, id))
		{
			continue;
		}

		return variable;
	}

	return NULL;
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

	// TODO: might consider stage, sprite == project->stage
	
	if ( ((*ret_variable) = local_variable_id(project->stage, id)) != NULL )
	{
		return TRUE;
	}

	if ( ((*ret_variable) = local_variable_id(sprite, id)) != NULL )
	{
		return FALSE;
	}

	return FALSE;
}

void blocc_project_link_audio_manager(BloccAudioManager* audio_manager, Project* project)
{
	if (audio_manager == NULL) return;
	if (project == NULL) return;

	unsigned long total_sounds = 0;

	for (size_t i=0; i<project->sprite_size; ++i)
		total_sounds += project->sprites[i]->sound_size;

	blocc_audio_allocate_sounds(audio_manager, total_sounds + 10);

	for (size_t i=0; i<project->sprite_size; ++i)
	{
		Sprite* sprite = project->sprites[i];

		if (sprite == NULL)
			continue;

		for (size_t j=0; j<sprite->sound_size; ++i)
		{
			BloccSpriteSound* sprite_sound = &sprite->sounds[j];

			if (sprite_sound == NULL)
				continue;
			
		}
	}
}
