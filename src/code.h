#pragma once

#include "bool.h"
#include "project.h"
#include "sprite.h"
#include <json-c/json_types.h>


bool blocc_project_sprite_parse_code(Project* project, Sprite* sprite, json_object* sprite_blocks_node);

// some opcode require the current project data (e.g. timer, username)
// seems like people depise two structs referring to each other by pointer.
void blocc_project_update_sprite(Project* project, Sprite* sprite);
Block* blocc_sprite_get_block_id(Sprite *sprite, char* id);
