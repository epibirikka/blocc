#pragma once

#include "reader.h"
#include "bool.h"

#include <cglm/types.h>
#include <time.h>

#include "sprite.h"

typedef struct Project
{
	int width;
	int height;

	int sprite_size;
	double framerate_interval;

	Sprite* sprites;

	double __measure_start_time;
	double __measure_tick_time;
	double __interval_update_tick;

	char* username;
} Project;

Project* blocc_project_parse(BloccReader* reader);
void blocc_project_init(Project* project);
void blocc_project_run_tick(Project* project);
void blocc_project_set_framerate(Project* project, int fps);
