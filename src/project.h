#pragma once

#include "sprite.h"

#define MAX_SPRITE_LIMIT 10000

typedef struct
{
	int spriteSize;
	Sprite sprites[MAX_SPRITE_LIMIT];
} Project;
