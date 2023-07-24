#include "code.h"
#include <math.h>
#include <stddef.h>
#define STB_IMAGE_IMPLEMENTATION
#define NANOSVG_IMPLEMENTATION
#define NANOSVGRAST_IMPLEMENTATION

#include "term.h"

#include "sprite.h"
#include "misc.h"
#include "variable.h"
#include "thread.h"
#include <json-c/json_object.h>

#include <json-c/json_types.h>
#include <json-c/linkhash.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "stb_image.h"

#include "nanosvg.h"
#include "nanosvgrast.h"

#include "glad/glad.h"

Block* sprite_block_get_id(Sprite* sprite, char* id)
{
	for (int i=0; i<sprite->blocks_size; i++)
	{
		if (strcmp(sprite->blocks[i].link_id, id))
			continue;

		return &sprite->blocks[i];
	}

	return NULL;
}

void blocc_sprite_set_position(Sprite* sprite, double nx, double ny)
{
	// fencing?
	
	double fenced_nx = max(min(nx, 240), -240);
	double fenced_ny = max(min(ny, 180), -180);

	sprite->x = fenced_nx;
	sprite->y = fenced_ny;
}

void blocc_sprite_set_direction(Sprite* sprite, double direction)
{
	if (sprite == NULL)
		return;

	// wrapClamp without fmod? that's something...
	double translated = fmod(direction + 270, 360) - (direction > 270 ? 360 : 180);
	
	sprite->direction = translated;
}

void blocc_sprite_set_radians(Sprite* sprite, double radians)
{
	blocc_sprite_set_direction(sprite, radians * 180.0f / M_PI);
}

double blocc_sprite_get_radians(Sprite* sprite)
{
	return (sprite->direction * M_PI / 180.0f);
}

enum VariableState blocc_json_variable_data_state(json_object* variable_value)
{
	enum json_type type = json_object_get_type(variable_value);

	switch (type)
	{
		case json_type_string:
		{
			char* str = (char*) json_object_get_string(variable_value);
			return ((strcmp(str, "true") == 0) || (strcmp(str, "false") == 0)) ? VARIABLE_BOOLEAN_STATE : VARIABLE_STRING_STATE;
		}
		// case json_type_boolean:
		// ^^ we'll see
		case json_type_double:
		{
			return VARIABLE_NUMBER_STATE;
		}
		default:
		{
			return VARIABLE_EMPTY_STATE;
		}
	}
}

void loop_over_variable_types(Sprite* sprite, char* id_name, json_object* variable_data)
{
	if (json_object_get_type(variable_data) != json_type_array || json_object_array_length(variable_data) != 2)
	{
		printf("not a valid variable type for variable key: %s %s\n", id_name, json_object_to_json_string_ext(variable_data, JSON_C_TO_STRING_PLAIN));
		return;
	}

	char* actual_name = (char*)json_object_get_string(json_object_array_get_idx(variable_data, 0));
	json_object* data = json_object_array_get_idx(variable_data, 1);

	if (json_object_get_type(data) == json_type_array)
	{
		// list
		List* list = blocc_list_new(actual_name);

		printf("%s\n", json_object_to_json_string(data));

		for (int i=0; i<min(json_object_array_length(data), MAX_LIST_LENGTH); ++i)
		{
			Variable tmp_var_data = blocc_variable_new("");
			blocc_variable_set_json(&tmp_var_data, json_object_array_get_idx(data, i));
			blocc_list_append(list, &tmp_var_data);
		}

		sprite->lists[sprite->__parse_variable_assign_index] = list;
	}
	else
	{
		// variable;
		Variable var = blocc_variable_new(actual_name);
		var.id = id_name;
		blocc_variable_set_json(&var, data);

		sprite->variables[sprite->__parse_variable_assign_index] = var;
	}

	sprite->__parse_variable_assign_index++;
}

Sprite* sprite_json_parse(struct Project* project, json_object* sprite_node_point, BloccReader* reader)
{
	Sprite* s = malloc(sizeof(Sprite));
	s->x = json_object_get_double(json_object_object_get(sprite_node_point, "x"));
	s->y = json_object_get_double(json_object_object_get(sprite_node_point, "y"));
	s->size = json_object_get_double(json_object_object_get(sprite_node_point, "size"));
	s->visible = json_object_get_boolean(json_object_object_get(sprite_node_point, "visible"));
	s->volume = json_object_get_double(json_object_object_get(sprite_node_point, "volume"));
	s->direction = json_object_get_double(json_object_object_get(sprite_node_point, "direction"));
	s->layer = json_object_get_int(json_object_object_get(sprite_node_point, "layerOrder"));
	s->draggable = json_object_get_boolean(json_object_object_get(sprite_node_point, "draggable"));
	s->name = (char *)json_object_get_string(json_object_object_get(sprite_node_point, "name"));
	s->costume_index = 0;

	s->failed = FALSE;
	s->rotation_style = ROTATE_ALL_AROUND;

	s->stage = (bool)json_object_get_boolean(json_object_object_get(sprite_node_point, "isStage"));
	s->name = (char*)json_object_get_string(json_object_object_get(sprite_node_point, "name"));

	s->blocks_size = 0;
	s->costume_size = 0;
	s->sound_size = 0;
	s->variables_size = 0;
	s->list_size = 0;
	s->paths_size = 0;

	if (s->stage)
	{
		s->x = 0;
		s->y = 0;
		s->size = 100;
		s->visible = TRUE;
	}
	else
	{
		char* rotationStyleText = (char*)json_object_get_string(json_object_object_get(sprite_node_point, "rotationStyle"));

		if (!strcmp(rotationStyleText, "all around"))
			s->rotation_style = ROTATE_ALL_AROUND;
		// if (strcmp(rotationStyleText, "all around") == 0)
		// if (strcmp(rotationStyleText, "all around") == 0)
		else
			s->rotation_style = ROTATE_NONE;
	}

	json_object* variables_node = json_object_object_get(sprite_node_point, "variables");
	json_object* lists_node = json_object_object_get(sprite_node_point, "lists");

	// s->variables = malloc(sizeof(s->variable_size) * s->variable_size);

	// at least not all if someone tried to do some json trickery :P
	json_object_object_foreach(variables_node, _k, _v) s->variables_size++;
	json_object_object_foreach(lists_node, _k2, _v2) s->list_size++;

	
	s->variables = (Variable*)malloc(sizeof(Variable) * s->variables_size);

	// ^^^^^^^^^^^^^^^^
	// NOTE:
	// this bug has driven me a little insane, you don't know how many segfaults and scooby doo tracing
	// this little ASTERISK did?
	//
	// besides, still new to c and i thought i know about pointer machinery
	// not yet, i still have to learn on keeping track of pointers. they're reckless sometimes 
	// like a car crashing to a wall.
	//
	// i thought it was the compiler, the zip library, image importing, but no. IT WAS SOMETHING ELSE
	//
	
	s->lists = (List**)malloc(sizeof(List*) * s->list_size);

	s->__parse_variable_assign_index = 0;
	json_object_object_foreach(variables_node, key, val)
		loop_over_variable_types(s, key, val);

	s->__parse_variable_assign_index = 0;
	json_object_object_foreach(lists_node, key2, val2)
		loop_over_variable_types(s, key2, val2);

	printf("loading code for %s...\n", s->name);

	// the best part of scratch ;)
	// *coding*
	//
	// can't forget that!
	
	blocc_project_sprite_parse_code(project, s, json_object_object_get(sprite_node_point, "blocks"));

	json_object* costumes_node = json_object_object_get(sprite_node_point, "costumes");
	json_object* sounds_node = json_object_object_get(sprite_node_point, "sounds");

	int json_costume_length = json_object_array_length(costumes_node);
	int json_sounds_length = json_object_array_length(sounds_node);

	printf("loading assets for %s... (%d)\n", s->name, json_costume_length + json_sounds_length);

	s->costumes = malloc(sizeof(Costume) * json_costume_length);
	s->costume_size = 0;

	s->sounds = malloc(sizeof(BloccSpriteSound) * json_sounds_length);
	s->sound_size = 0;

	for (size_t i=0; i<json_sounds_length; ++i)
	{
		json_object* sound_node_point = json_object_array_get_idx(sounds_node, i);

		char* sound_name = (char*)json_object_get_string(json_object_object_get(sound_node_point, "name"));
		char* sound_filename = (char*)json_object_get_string(json_object_object_get(sound_node_point, "md5ext"));

		// printf("%s %s\n", sound_name, sound_filename);

		unsigned long sound_filesize = 0;
		char* sound_file_contents = blocc_read_file_contents(reader->main_zip, sound_filename, &sound_filesize);

		BloccSpriteSound* sprite_sound = &s->sounds[i];
		sprite_sound->name = sound_name;
		sprite_sound->size = 0;
		sprite_sound->filedata = sound_file_contents;
	}

	stbi_set_flip_vertically_on_load(TRUE);

	for (size_t i=0; i<json_costume_length; ++i)
	{
		json_object* costume_node_point = json_object_array_get_idx(costumes_node, i);

		char* costume_name = (char*)json_object_get_string(json_object_object_get(costume_node_point, "name"));
		char* costume_asset_id = (char*)json_object_get_string(json_object_object_get(costume_node_point, "assetId"));
		char* data_format = (char*)json_object_get_string(json_object_object_get(costume_node_point, "dataFormat"));

		// down dirty, project.json 3.0
		// ( some costumes don't have md5ext, >:((( )
		
		size_t str_filename_size = (strlen(costume_asset_id) + strlen(data_format) + 1);
		char* costume_filename = malloc(sizeof(char) * str_filename_size);
		memset(costume_filename, 0, str_filename_size);

		sprintf(costume_filename, "%s.%s", costume_asset_id, data_format);

		///////

		unsigned char* img_data = NULL;
		int img_width, img_height, img_channels;

		unsigned long filesize = 0;

		char* image_file_contents = blocc_read_file_contents(reader->main_zip, costume_filename, &filesize);
		// char* image_file_contents = malloc(1);

		if (!strcmp(data_format, "svg"))
		{
			struct NSVGimage* image = nsvgParse(image_file_contents, "px", 96);

			if (image == NULL)
			{
				printf("%s failed to parse svg %s as %s\n", TERM_ERROR("costume error"), costume_filename, costume_name);
				continue;
			}

			NSVGrasterizer *rast = nsvgCreateRasterizer();

			if (rast == NULL)
			{
				printf("%s failed to init nsvgRasterizer for, %s as %s\n", TERM_ERROR("costume error"), costume_filename, costume_name);
				continue;
			}

			img_width = (int)image->width;
			img_height = (int)image->height;

			img_data = malloc(img_width * img_height * 4);

			nsvgRasterize(rast, image, 0, 0, 1, img_data, img_width, img_height, img_width*4);

			nsvgDeleteRasterizer(rast);
			nsvgDelete(image);
		}
		else if (!strcmp(data_format, "png"))
		{

			// stbi_load_from_memory();
			img_data = stbi_load_from_memory((unsigned char*)image_file_contents, filesize, &img_width, &img_height, &img_channels, 0);

			free(image_file_contents);
		}
		else
		{
			printf("%s unsupported format %s (%s as %s)\n", TERM_ERROR("costume error"), data_format, costume_filename, costume_name);
		}

		if (img_data != NULL)
		{
			GLuint texture_id;
			glActiveTexture(GL_TEXTURE0);
			glGenTextures(1, &texture_id);
			glBindTexture(GL_TEXTURE_2D, texture_id);

			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, img_width, img_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, img_data);
			glGenerateMipmap(GL_TEXTURE_2D);

			Costume costume = {};
			costume.name = costume_name;
			costume.texture_id = texture_id;
			costume.width = img_width;
			costume.height = img_height;

			s->costumes[s->costume_size++] = costume;

			stbi_image_free(img_data);
		}

		free(costume_filename);
	}

	s->threads = malloc(sizeof(Thread) * THREAD_LIMIT);

	for (int i=0; i<THREAD_LIMIT; ++i)
		blocc_thread_init(&s->threads[i], &project->thread_relate);

	printf("initalized sprite %s (variables: %d, costumes: %d, sounds: %d)\n", s->name, s->variables_size + s->list_size, s->costume_size, s->sound_size);

	blocc_sprite_set_radians(s, M_PI);

	return s;
}

Thread* blocc_sprite_thread_start(Sprite* sprite, ScriptPath* path)
{
	if (sprite == NULL)
		return NULL;

	if (path == NULL)
		return NULL;

	if (path->sequence == NULL || path->sequence_size <= 0)
	{
		fprintf(stderr, "path->sequence_size = 0\n");
		return NULL;
	}

	for (int i=0; i<THREAD_LIMIT; ++i)
	{
		Thread* thread = &sprite->threads[i];

		if (!thread->retired)
			continue;

		thread->retired = FALSE;
		thread->path = path;
		thread->read_index = 0;

		return thread;
	}

	fprintf(stderr, "all threads in sprite %s are active and full\n", sprite->name);
	return NULL;
}

void blocc_sprite_free(Sprite* sprite)
{
	if (sprite == NULL)
		return;

	free(sprite->costumes);
	free(sprite->paths);

	for (int i=0; i<sprite->blocks_size; ++i)
	{
		Block* block = &sprite->blocks[i];

		if (block == NULL)
		{
			continue;
		}

		for (int j=0; i<block->inputs_size; ++j)
		{
		}

		free(block->inputs);
	}

	free(sprite->blocks);

	// TODO: free list
	
	free(sprite->variables);

	free(sprite);
}
