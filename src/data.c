#include "data.h"
#include "term.h"
#include <stdio.h>
#include <string.h>

enum BloccOpcode lookup_blocc_opcode(char* opcode_id)
{
	for (int i=0; i<=sizeof(__opcode_lookup)/sizeof(__opcode_lookup[0]); ++i)
	{
		if (!strcmp(opcode_id, __opcode_lookup[i].match_string))
		{
			return __opcode_lookup[i].target;
		}
	}

	fprintf(stderr, "%s as: %s\n", TERM_ERROR("unknown opcode"), opcode_id);
	return OPCODE_UNKNOWN;
}
