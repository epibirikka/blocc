#include "data.h"
#include "term.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <GLFW/glfw3.h>

// cope
#define LOOKUP_CODE(lookup_table, statement, ret_do_code) \
	for (size_t i=0; i<=sizeof(lookup_table)/sizeof(lookup_table[0]); ++i) \
	{ \
		if (statement) \
		{ \
			return ret_do_code; \
		} \
	} \

#define LOOKUP_ITEM(lookup_table, index) lookup_table[index]

enum BloccOpcode lookup_blocc_opcode(char* opcode_id)
{
	LOOKUP_CODE(
		__opcode_lookup, 
		!strcmp(__opcode_lookup[i].match_string, opcode_id), 
		__opcode_lookup[i].target
	)

	fprintf(stderr, "%s as: %s\n", TERM_ERROR("unknown opcode"), opcode_id);
	return OPCODE_UNKNOWN;
}

enum BloccOpcode lookup_blocc_menu_associate(enum BloccOpcode opcode)
{
	LOOKUP_CODE(
		__menu_associate_lookup,
		__menu_associate_lookup[i].match == opcode,
		__menu_associate_lookup[i].target
	)

	fprintf(stderr, "%s as: %s\n", TERM_ERROR("no menu associate"), __opcode_lookup[opcode].match_string);
	return OPCODE_UNKNOWN;
}

enum BloccShape lookup_blocc_shape(enum BloccOpcode opcode)
{
	LOOKUP_CODE(
		__shape_lookup,
		__shape_lookup[i].match == opcode,
		__shape_lookup[i].target
	)

	fprintf(stderr, "%s as: %s (impossible to define)\n", TERM_ERROR("no shape associate"), debug_op(opcode));
	return BLOCKSHAPE_UNDEFINED;
}

int lookup_glfw_key_from_block(char* keyoption)
{
	LOOKUP_CODE(
		__glfw_key_associate_look,
		!strcmp(__glfw_key_associate_look[i].match_option, keyoption),
		__glfw_key_associate_look[i].glfw_key
	)

	return GLFW_KEY_UNKNOWN;
}

char* debug_op(enum BloccOpcode opcode)
{
	return __opcode_lookup[opcode].match_string;
	
	LOOKUP_CODE(
		__opcode_lookup, 
		__opcode_lookup->target == opcode,
		__opcode_lookup[i].match_string
	)

	return "(nonlisted opcode)";
}

void debug_char(unsigned char* a, long size)
{
	printf("debug_char - ");

	for (int i=0; i<size; ++i)
		printf("%d ", a[i]);

	printf("\n");
}
