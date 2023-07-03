#pragma once

#include "sprite.h"
#include "reader.h"
#include "bool.h"

typedef struct
{
	int sprite_size;
	bool failed;
	Sprite* sprites;
} Project;

Project* blocc_project_parse(BloccReader* reader);
