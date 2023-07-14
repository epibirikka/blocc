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
#include <unistd.h>



BlockInput* blocc_input_get_name(Block* block, char* name)
{
	for (int i=0; i<block->inputs_size; ++i)
		if (!strcmp(name, block->inputs[i].input_data.name))
			return &block->inputs[i];
	return NULL;
}

void blocc_project_update_sprite(Project* project, Sprite* sprite)
{
	
}

void block_parse(Sprite* sprite, Block* block, json_object* block_json_node)
{
	// uhhhhh
	block->opcode = lookup_blocc_opcode((char*)json_object_get_string(json_object_object_get(block_json_node, "opcode")));
	block->shape = lookup_blocc_shape(block->opcode);

	json_object* next_node = json_object_object_get(block_json_node, "next");
	json_object* parent_node = json_object_object_get(block_json_node, "parent");

	switch (json_object_get_type(next_node))
	{
		case json_type_null:
			block->next_id = NULL;
		case json_type_string:
			block->next_id = (char*)json_object_get_string(next_node);
			break;
		default:
			break;
	}

	switch (json_object_get_type(parent_node))
	{
		case json_type_null:
			block->parent_id = NULL;
		case json_type_string:
			block->parent_id = (char*)json_object_get_string(parent_node);
			break;
		default:
			break;
	}

	json_object* inputs_node = json_object_object_get(block_json_node, "inputs");
	json_object* fields_node = json_object_object_get(block_json_node, "fields");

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
		// i assume that the json library 
		// loads from the project.json file 
		// and loads them in order like the original json file
		//
		// this will be good enough
		
		if (json_object_get_type(input_val) != json_type_array)
		{
			continue;
		}

		BlockInput inp;
		inp.input_data = blocc_variable_new(input_name);
		inp.block_ref = NULL;

		json_object* shadow_static_input = json_object_array_get_idx(input_val, 1);
		inp.debug = shadow_static_input;

		switch (json_object_get_type(shadow_static_input))
		{
			case json_type_string:
			{
				inp.input_type = BLOCKINPUT_EXPRESSION;
				blocc_variable_set_string(&inp.input_data, (char*)json_object_get_string(shadow_static_input));
				break;
			}
			case json_type_array:
			{
				inp.input_type = BLOCKINPUT_STATIC;
				

				int parse_type = json_object_get_int(json_object_array_get_idx(shadow_static_input, 0));
				char* parse_data = (char *)json_object_get_string(json_object_array_get_idx(shadow_static_input, 1));

				switch (parse_type)
				{
					case 4: // number
						blocc_variable_set_number(&inp.input_data, strtod(parse_data, NULL));
						break;
					case 10: // string
						blocc_variable_set_string(&inp.input_data, parse_data);
						break;
					case 12: // variable
						inp.input_data.state = VARIABLE_VARIABLEPOINTER_STATE;
						inp.input_data.variable_pointer = NULL;
						inp.input_data.data.string_data = (char*)json_object_get_string(json_object_array_get_idx(shadow_static_input, 2));
						// ^ we haven't finished loading the variables from the project yet

						break;
					default:
						break;
				}
				break;
			}
			default:
				break;
		}

		block->inputs[block_input_index_assign++] = inp;
	}

	json_object_object_foreach(fields_node, field_name, field_node)
	{
		// printf("%s %s\n", field_name, json_object_to_json_string(field_node));
	}

	// might wanna consider arg length
}

Block* blocc_sprite_get_block_id(Sprite *sprite, char *id)
{
	if (id == NULL)
		return NULL;

	for (int i=0; i<sprite->blocks_size; ++i)
		if (!strcmp(id, sprite->blocks[i].link_id))
			return &sprite->blocks[i];
	return NULL;
}

bool blocc_block_is_shape_imperative(Block* block)
{
	return block->shape == BLOCKSHAPE_BLOCK || block->shape == BLOCKSHAPE_WRAP;
}

void loop_through_input_map(Block* expression, int* order_size, Block* order[])
{
	// printf("%p %p", order_size, order);
	(order)[(*order_size)] = expression;
	(*order_size)++;

	for (int i=0; i<expression->inputs_size; ++i)
	{
		BlockInput* blockinp = &expression->inputs[i];

		if (blockinp->input_type != BLOCKINPUT_EXPRESSION)
		{
			continue;
		}

		loop_through_input_map(blockinp->block_ref, order_size, order);
	}
}

ExpressionSequence* blocc_expression_sequence_roadmap(Block* block)
{
	if (block->shape != BLOCKSHAPE_REPORTER || block->parent == NULL || block->parent->shape == BLOCKSHAPE_REPORTER)
	{
		return NULL;
	}

	ExpressionSequence* n_seq = malloc(sizeof(ExpressionSequence));
	n_seq->sequence_size = 0;
	n_seq->current_data = blocc_variable_new("");

	Block* order[10000];
	int order_size = 0;

	int i = 0;

	// TODO: maybe a non-recursive approach?
	
	loop_through_input_map(block, &order_size, order);

	n_seq->sequence_size = order_size;
	n_seq->sequence = malloc(sizeof(Block*) * n_seq->sequence_size);

	int j = 0;
	for (int i=order_size-1; i>=0; --i)
	{
		n_seq->sequence[j] = order[i];
		j++;
	}
	
	return n_seq;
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
		Block n_block;
		n_block.link_id = key;

		block_parse(sprite, &n_block, val);

		sprite->blocks[block_assign_index++] = n_block;
	}

	// link blocks
	// we're done loading our blocks
	//
	// so we can let runners where to start and continue
	
	Block* start_blocks[15000]; // i love programming in c
	int start_block_size = 0;

	for (int i=0; i<sprite->blocks_size; ++i)
	{
		Block* block = &sprite->blocks[i];
		block->parent = blocc_sprite_get_block_id(sprite, block->parent_id);
		block->next = blocc_sprite_get_block_id(sprite, block->next_id);

		for (int j=0; j<block->inputs_size; ++j)
		{
			BlockInput* blockinp = &block->inputs[j];

			if (blockinp->input_type != BLOCKINPUT_EXPRESSION)
			{
				continue;
			}

			char* ref_id = malloc(blockinp->input_data.string_length);
			blocc_variable_get_string(&blockinp->input_data, ref_id, blockinp->input_data.string_length);

			Block* block_ref_id = blocc_sprite_get_block_id(sprite, ref_id);
			blockinp->block_ref = block_ref_id;

			// substack first block -> a substack (branching)
			//
			// repeat 10:
			// 	  no other block
			//    repeat until <not lol> <--
			//
			// also substack is a BLOCKINPUT_EXPRESSION apparently...
			
			free(ref_id);

			if (blockinp->block_ref != NULL && blocc_block_is_shape_imperative(blockinp->block_ref))
			{
				start_blocks[start_block_size++] = blockinp->block_ref;
			}
		}

		// to "interpret" block by block to roadmap
		if ((block->shape == BLOCKSHAPE_HAT || block->shape == BLOCKSHAPE_WRAP) && block->next != NULL)
		{
			start_blocks[start_block_size++] = block->next;
		}
	}

	
	for (int i=0; i<sprite->blocks_size; ++i)
	{
		Block* child_assumed_reporter = &sprite->blocks[i];

		ExpressionSequence* seq = blocc_expression_sequence_roadmap(child_assumed_reporter);

		if (seq == NULL || seq->sequence_size <= 0)
		{
			continue;
		}
		
		Block* parent = child_assumed_reporter->parent;

		if (parent == NULL)
		{
			continue; // why not
		}

		for (int j=0; j<parent->inputs_size; ++j)
		{
			BlockInput* inp = &parent->inputs[j];

			if (inp == NULL || inp->input_type != BLOCKINPUT_EXPRESSION)
			{
				continue;
			}
			
			inp->expression = seq;

			break;
		}
	}

	// lets roadmap
	
	for (int i=0; i<start_block_size; ++i)
	{
		Block* start = start_blocks[i];
		Block* current = start;

		Block* order[10000];
		int order_size = 0;

		while (current != NULL)
		{
			order[order_size++] = current;
			current = current->next;
		}

		ScriptPath path = {.sequence_size=order_size};
		path.sequence = malloc(sizeof(Block*) * path.sequence_size);

		// thinking about memcpy
		int j = 0;
		for (int i=0; i<order_size; ++i)
		{
			path.sequence[j++] = order[i];
		}

		break;
	}

	return TRUE;
}

void blocc_project_link_variable_reporters(Project* project, Sprite* sprite)
{
	// we're done with constructing the variables, and our variable-referenced BlockInputs are 
	// still string ids
	
	if (sprite == NULL)
	{
		return;
	}

	for (int i=0; i<sprite->blocks_size; ++i)
	{
		Block* block = &sprite->blocks[i];

		if (block == NULL || block->inputs_size <= 0)
		{
			continue;
		}

		for (int j=0; j<block->inputs_size; ++j)
		{
			BlockInput* input = &block->inputs[j];

			if (input == NULL || input->input_data.state != VARIABLE_VARIABLEPOINTER_STATE)
			{
				continue;
			}

			blocc_project_local_variable_id(project, sprite, input->input_data.data.string_data, &input->input_data.variable_pointer);

			if (input->input_data.variable_pointer != NULL)
			{
				continue;
			}

			fprintf(stderr, "%s cannnot find variable by id, %s\n", TERM_ERROR("post-construct variable linker"), input->input_data.data.string_data);
		}
	}
}
