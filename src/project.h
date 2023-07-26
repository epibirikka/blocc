#pragma once

#include "audio.h"
#include "interpreter.h"
#include "reader.h"
#include "bool.h"

#include <cglm/types.h>
#include <time.h>

#include "sprite.h"

typedef struct Project
{
	int width;
	int height;
	bool failed;

	int sprite_size;
	double framerate_interval;

	Sprite** sprites;
	Sprite* stage;

	double __measure_start_time;
	double __measure_tick_time;
	double __interval_update_tick;

	GLFWwindow* window;
	double delta;

	double project_mouse_x;
	double project_mouse_y;
	long double timer;

	char* username;
} Project;

void blocc_project_parse(BloccReader* reader, Project* edit_p);
void blocc_project_init(Project* project);
void blocc_project_run_tick(Project* project);
void blocc_project_set_framerate(Project* project, int fps);
void blocc_project_calculate_project_mouse(Project* project, GLFWwindow* window, double mouse_left, double mouse_top, double* ret_project_x, double* ret_project_y);

// bool return if a sprite is global (or is stage)
bool blocc_project_local_variable_id(Project* project, Sprite* sprite, char* id, Variable** ret_variable);

void blocc_project_link_audio_manager(BloccAudioManager* audio_manager, Project* project);
