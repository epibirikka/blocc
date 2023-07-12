#include "data.h"
#include "term.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// cope
#define LOOKUP_CODE(lookup_table, statement, ret_do_code) \
	for (int i=0; i<=sizeof(lookup_table)/sizeof(lookup_table[0]); ++i) \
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

	fprintf(stderr, "%s as: %s\n (impossible to define)", TERM_ERROR("no shape associate"), __opcode_lookup[opcode].match_string);
	return BLOCKSHAPE_UNDEFINED;
}

char* __debug_opcode_lookup(enum BloccOpcode opcode)
{
	return __opcode_lookup[opcode].match_string;
}
