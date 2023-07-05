#pragma once

#include "sprite.h"
#include "reader.h"
#include "bool.h"

#include <time.h>

typedef struct
{
	int sprite_size;
	bool failed;
	Sprite* sprites;

	clock_t __measure_start_time;
} Project;

Project* blocc_project_parse(BloccReader* reader);
void blocc_project_init(Project* project);
void blocc_project_run_tick(Project* project);
