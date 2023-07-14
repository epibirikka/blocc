#pragma once

#include "interpreter.h"
#include "reader.h"
#define MAX_VARIABLE_LIMIT 10000
#define MAX_COSTUME_LIMIT 10000

#include <json-c/json_object.h>
#include "variable.h"
#include "bool.h"

#include "glad/glad.h"

struct Project;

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

typedef struct {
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

	Variable* variables;
	List** lists; // convert to list** to list* for stack heap
	Costume* costumes;
	
	int __parse_variable_assign_index;

	Block* blocks;
} Sprite;

Block* sprite_block_get_id(Sprite* sprite, char* id);
Sprite* sprite_json_parse(struct Project* project, struct json_object* sprite_node_point, BloccReader* reader);
void blocc_sprite_free(Sprite* sprite);
