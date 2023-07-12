#pragma once

// welcome to c,
// not only you should handle pointers and think in procedural programming,
// but to hardcode 2 minute mp3 files by hand.
//
// but the tradeoff would be performance instead of comparing strings slow with strcmp();
// this is tedious

enum BloccShape
{
	BLOCKSHAPE_UNDEFINED, // impossible
	BLOCKSHAPE_BLOCK, // considering cap, but it's usually next = null
	BLOCKSHAPE_REPORTER,
	BLOCKSHAPE_HAT,
	BLOCKSHAPE_WRAP, // also unknown as c blocks by the scratch wiki
	BLOCKSHAPE_MENU,
};

enum BloccOpcode {
	OPCODE_MOTION_MOVESTEPS,
	OPCODE_MOTION_POINTINDIRECTION,
	OPCODE_MOTION_POINTTOWARDS,
	OPCODE_MOTION_POINTTOWARDS_MENU,
	OPCODE_MOTION_GLIDESECSTOXY,

	OPCODE_LOOKS_SAY,
	OPCODE_LOOKS_SAYFORSECS,

	OPCODE_CONTROL_WAIT,
	OPCODE_CONTROL_WAITUNTIL,
	OPCODE_CONTROL_REPEATUNTIL,

	OPCODE_EVENT_WHENFLAGCLICKED,

	OPCODE_SENSING_USERNAME,
	OPCODE_SENSING_TIMER,
	OPCODE_SENSING_KEYPRESSED,
	OPCODE_SENSING_KEYOPTIONS,
	OPCODE_SENSING_DISTANCETO,
	OPCODE_SENSING_DISTANCETOMENU,

	OPCODE_OPERATOR_ADD,
	OPCODE_OPERATOR_SUBTRACT,
	OPCODE_OPERATOR_MULTIPLY,

	OPCODE_OPERATOR_JOIN,
	OPCODE_OPERATOR_RANDOM,

	OPCODE_DATA_SETVARIABLETO,

	OPCODE_UNKNOWN
};

// and then a fields lookup table to make it
// convenient to do stuff,
//
// maybe i'll add "secret" (open source idot) variable types internal for more convenience. (not sure what it is)

const static struct {
	enum BloccOpcode target;
	char* match_string;
} __opcode_lookup[] = {
	{OPCODE_MOTION_MOVESTEPS, "motion_movesteps"},
	{OPCODE_MOTION_POINTINDIRECTION, "motion_pointindirection"},
	{OPCODE_MOTION_POINTTOWARDS, "motion_pointtowards"},
	{OPCODE_MOTION_POINTTOWARDS_MENU, "motion_pointtowards_menu"},

	{OPCODE_MOTION_GLIDESECSTOXY, "motion_glidesecstoxy"},

	{OPCODE_LOOKS_SAY, "looks_say"},
	{OPCODE_LOOKS_SAYFORSECS, "looks_sayforsecs"},

	// watch out for the '_'!
	{OPCODE_CONTROL_WAIT, "control_wait"},
	{OPCODE_CONTROL_WAITUNTIL, "control_wait_until"},
	{OPCODE_CONTROL_REPEATUNTIL, "control_repeat_until"},

	{OPCODE_EVENT_WHENFLAGCLICKED, "event_whenflagclicked"},

	{OPCODE_SENSING_USERNAME, "sensing_username"},
	{OPCODE_SENSING_TIMER, "sensing_timer"},
	{OPCODE_SENSING_KEYPRESSED, "sensing_keypressed"},
	{OPCODE_SENSING_KEYOPTIONS, "sensing_keyoptions"},
	{OPCODE_SENSING_DISTANCETO, "sensing_distanceto"},
	{OPCODE_SENSING_DISTANCETOMENU, "sensing_distancetomenu"},

	{OPCODE_OPERATOR_ADD, "operator_add"},
	{OPCODE_OPERATOR_SUBTRACT, "operator_subtract"},
	{OPCODE_OPERATOR_MULTIPLY, "operator_multiply"},
	{OPCODE_OPERATOR_JOIN, "operator_join"},
	{OPCODE_OPERATOR_RANDOM, "operator_random"},

	{OPCODE_DATA_SETVARIABLETO, "data_setvariableto"},
};

const static struct {
	enum BloccOpcode match;
	enum BloccShape target;
} __shape_lookup[] = {
	{OPCODE_MOTION_MOVESTEPS, BLOCKSHAPE_BLOCK},
	{OPCODE_MOTION_POINTINDIRECTION, BLOCKSHAPE_BLOCK},
	{OPCODE_MOTION_POINTTOWARDS, BLOCKSHAPE_BLOCK},
	{OPCODE_MOTION_POINTTOWARDS_MENU, BLOCKSHAPE_MENU},
	{OPCODE_MOTION_GLIDESECSTOXY, BLOCKSHAPE_BLOCK},

	{OPCODE_LOOKS_SAY, BLOCKSHAPE_BLOCK},
	{OPCODE_LOOKS_SAYFORSECS, BLOCKSHAPE_BLOCK},

	// watch out for the '_'!
	{OPCODE_CONTROL_WAIT, BLOCKSHAPE_BLOCK},
	{OPCODE_CONTROL_WAITUNTIL, BLOCKSHAPE_BLOCK},
	{OPCODE_CONTROL_REPEATUNTIL, BLOCKSHAPE_WRAP},

	{OPCODE_EVENT_WHENFLAGCLICKED, BLOCKSHAPE_HAT},

	{OPCODE_SENSING_USERNAME, BLOCKSHAPE_REPORTER},
	{OPCODE_SENSING_TIMER, BLOCKSHAPE_REPORTER},
	{OPCODE_SENSING_KEYPRESSED, BLOCKSHAPE_REPORTER},
	{OPCODE_SENSING_KEYOPTIONS, BLOCKSHAPE_MENU},
	{OPCODE_SENSING_DISTANCETO, BLOCKSHAPE_REPORTER},
	{OPCODE_SENSING_DISTANCETOMENU, BLOCKSHAPE_MENU},

	{OPCODE_OPERATOR_ADD, BLOCKSHAPE_REPORTER},
	{OPCODE_OPERATOR_SUBTRACT, BLOCKSHAPE_REPORTER},
	{OPCODE_OPERATOR_MULTIPLY, BLOCKSHAPE_REPORTER},
	{OPCODE_OPERATOR_JOIN, BLOCKSHAPE_REPORTER},
	{OPCODE_OPERATOR_RANDOM, BLOCKSHAPE_REPORTER},

	{OPCODE_DATA_SETVARIABLETO, BLOCKSHAPE_BLOCK},
};

const static struct {
	enum BloccOpcode match;
	enum BloccOpcode target;
} __menu_associate_lookup[] = {
	{OPCODE_MOTION_POINTTOWARDS, OPCODE_MOTION_POINTTOWARDS_MENU},
	{OPCODE_SENSING_DISTANCETO, OPCODE_SENSING_DISTANCETOMENU},
	{OPCODE_SENSING_KEYPRESSED, OPCODE_SENSING_KEYOPTIONS},
};

enum BloccOpcode lookup_blocc_opcode(char* opcode_id);
enum BloccOpcode lookup_blocc_menu_associate(enum BloccOpcode opcode);
enum BloccShape lookup_blocc_shape(enum BloccOpcode opcode);

// debug
char* __debug_opcode_lookup(enum BloccOpcode opcode);
