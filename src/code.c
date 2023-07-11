#include "code.h"
#include "bool.h"
#include "data.h"
#include "interpreter.h"
#include "term.h"
#include "variable.h"
#include <json-c/json_object.h>
#include <stdio.h>
#include <stdlib.h>

#include <json-c/json_types.h>
#include <json-c/linkhash.h>
#include <string.h>

void blocc_project_update_sprite(Project* project, Sprite* sprite)
{
	
}

void block_tackle_menus(Block* block)
{
}

void block_parse(Sprite* sprite, Block* block, json_object* block_json_node)
{
	// uhhhhh
	
	json_object* inputs_node = json_object_object_get(block_json_node, "inputs");
	json_object* fields_node = json_object_object_get(block_json_node, "inputs");

	if (json_object_get_type(inputs_node) != json_type_object || json_object_get_type(fields_node) != json_type_object)
	{
		return;
	}

	block->inputs_size = json_object_object_length(inputs_node);
	block->fields_size = json_object_object_length(fields_node);

	block->inputs = malloc(sizeof(BlockInput) * block->inputs_size);
	block->fields = malloc(sizeof(Variable) * block->fields_size);

	// run block -> eval input with binary tree
	
	int block_input_index_assign = 0;

	json_object_object_foreach(inputs_node, input_name, input_val)
	{
		if (json_object_get_type(input_val) != json_type_array)
		{
			continue;
		}

		char debug_input_name[150];
		strcat(debug_input_name, "inp_%");
		strcat(debug_input_name, input_name);

		BlockInput* inp = malloc(sizeof(BlockInput));
		inp->input_data = blocc_variable_new(debug_input_name);
		inp->block_ref = NULL;

		json_object* shadow_static_input = json_object_array_get_idx(input_val, 1);


		switch (json_object_get_type(shadow_static_input))
		{
			case json_type_string:
			{
				inp->input_type = BLOCKINPUT_EXPRESSION;
				blocc_variable_set_string(inp->input_data, (char*)json_object_get_string(shadow_static_input));
				printf("%s%s%s %s %s\n", TERM_MODE("1;31"), block->link_id, TERM_MODE("0"), json_object_to_json_string(input_val), json_object_to_json_string(shadow_static_input));

				break;
			}
			case json_type_array:
			{
				inp->input_type = BLOCKINPUT_STATIC;
				

				int parse_type = json_object_get_int(json_object_array_get_idx(shadow_static_input, 0));
				char* parse_data = (char *)json_object_get_string(json_object_array_get_idx(shadow_static_input, 1));

				switch (parse_type)
				{
					case 4: // number
						blocc_variable_set_number(inp->input_data, strtod(parse_data, NULL));
						break;
					case 10: // string
						blocc_variable_set_string(inp->input_data, parse_data);
						break;
					default:
						break;
				}
				break;
			}
			default:
				break;
		}

		block->inputs[block_input_index_assign++] = *inp;
	}

	// might wanna consider arg length
}

Block* blocc_sprite_get_block_id(Sprite *sprite, char *id)
{
	for (int i=0; i<sprite->blocks_size; ++i)
		if (!strcmp(id, sprite->blocks[i].link_id))
			return &sprite->blocks[i];
	return NULL;
}

bool blocc_project_sprite_parse_code(Project* project, Sprite* sprite, json_object* sprite_blocks_node)
{
	if (json_object_get_type(sprite_blocks_node) != json_type_object)
	{
		fprintf(stderr, "%s %s: 'blocks' object empty\n", TERM_ERROR("code parser"), sprite->name);
		return FALSE;
	}

	int json_blocks_length = json_object_object_length(sprite_blocks_node);

	if (json_blocks_length <= 0)
	{
		fprintf(stderr, "%s %s: absolutely no blocks?\n", TERM_ERROR("code parser"), sprite->name);
		return FALSE;
	}

	sprite->blocks_size = json_blocks_length;
	sprite->blocks = malloc(sizeof(Block) * sprite->blocks_size);

	int block_assign_index = 0;

	json_object_object_foreach(sprite_blocks_node, key, val)
	{
		Block* n_block = malloc(sizeof(Block));
		n_block->opcode = lookup_blocc_opcode((char*)json_object_get_string(json_object_object_get(val, "opcode")));
		n_block->link_id = key;

		block_parse(sprite, n_block, val);
		block_tackle_menus(n_block);

		sprite->blocks[block_assign_index++] = *n_block;
	}

	// link blocks
	for (int i=0; i<sprite->blocks_size; ++i)
	{
		Block* block = &sprite->blocks[i];

		printf("{HEAD %s %s} -> ", __opcode_lookup[(int)block->opcode].match_string, block->link_id);

		for (int j=0; j<block->inputs_size; ++j)
		{
			BlockInput* blockinp = &block->inputs[j];

			if (blockinp->input_type != BLOCKINPUT_EXPRESSION)
			{
				continue;
			}

			Block* block_ref_id = blocc_sprite_get_block_id(sprite, blocc_variable_get_string(blockinp->input_data));
			blockinp->block_ref = (struct Block*)block_ref_id;
			printf("{%s %s} ", __opcode_lookup[(int)blockinp->block_ref->opcode].match_string, block_ref_id->link_id);
		}

		printf("\n");
	}

	return TRUE;
}
