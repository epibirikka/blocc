#pragma once

#include "audio.h"
#include "interpreter.h"
#include "reader.h"
#include <stddef.h>
#define MAX_VARIABLE_LIMIT 10000
#define MAX_COSTUME_LIMIT 10000

#include <json-c/json_object.h>
#include "variable.h"
#include "bool.h"

#include "glad/glad.h"

typedef struct Project Project;

enum SpriteRotationStyle {
	ROTATE_ALL_AROUND,
	ROTATE_LEFT_RIGHT,
	ROTATE_NONE,
};

// [x y] [ux, uy]
static const GLfloat sprite_vertices[] = {
	-1, 1, 0, 0, 0,
	1, 1, 0, 1, 0,
	-1, -1, 0, 0, 1,
	1, 1, 0, 1, 0,
	-1, -1, 0, 0, 1,
	1, -1, 0, 1, 1,
};

typedef struct
{
	char* name;
	int width;
	int height;
	GLuint texture_id;
} Costume;

#define THREAD_LIMIT 2000

typedef struct
{
	BloccSound* sound;
	char* name;
	char* filedata;
	size_t size;
} BloccSpriteSound;

typedef struct Sprite Sprite;

struct Sprite {
	// general info
	bool failed;

	char* name;
	bool stage;
	
	bool visible;
	bool draggable;

	int layer;
	int costume_index;

	double volume;
	double direction;
	double x;
	double y;
	double size;
	double music_tempo;

	enum SpriteRotationStyle rotation_style;

	int costume_size;
	int sound_size;
	int variables_size;
	int list_size;
	int blocks_size;
	int paths_size;

	Variable* variables;
	List** lists; // convert to list** to list* for stack heap
	Costume* costumes;
	BloccSpriteSound* sounds;
	
	int __parse_variable_assign_index;

	Thread* threads;
	Block* blocks;
	ScriptPath* paths;
};

Block* sprite_block_get_id(Sprite* sprite, char* id);
Sprite* sprite_json_parse(Project* project, struct json_object* sprite_node_point, BloccReader* reader);
void blocc_sprite_free(Sprite* sprite);

void blocc_sprite_set_position(Sprite* sprite, double nx, double ny);
void blocc_sprite_set_direction(Sprite* sprite, double direction);
void blocc_sprite_set_radians(Sprite* sprite, double radians);
double blocc_sprite_get_radians(Sprite* sprite);

Thread* blocc_sprite_thread_start(Sprite* sprite, ScriptPath* path);
