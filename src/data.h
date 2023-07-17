#pragma once

// welcome to c,
// not only you should handle pointers and think in procedural programming,
// but to hardcode 2 minute mp3 files by hand.
//
// but the tradeoff would be performance instead of comparing strings slow with strcmp();
// this is tedious

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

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
	OPCODE_CONTROL_FOREVER,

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
	OPCODE_OPERATOR_DIVIDE,

	OPCODE_OPERATOR_JOIN,
	OPCODE_OPERATOR_RANDOM,
	OPCODE_OPERATOR_MODULO,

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

	{OPCODE_CONTROL_FOREVER, "control_forever"},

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
	{OPCODE_OPERATOR_DIVIDE, "operator_divide"},

	{OPCODE_OPERATOR_JOIN, "operator_join"},
	{OPCODE_OPERATOR_RANDOM, "operator_random"},
	{OPCODE_OPERATOR_MODULO, "operator_modulo"},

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

const static struct {

} __field_associate_lookup[] = {};

enum BloccOpcode lookup_blocc_opcode(char* opcode_id);
enum BloccOpcode lookup_blocc_menu_associate(enum BloccOpcode opcode);
enum BloccShape lookup_blocc_shape(enum BloccOpcode opcode);

// debug
char* debug_op(enum BloccOpcode opcode);
void debug_char(unsigned char* a, long size);

// specific block categories

enum BloccSpriteType {
	SPRITETYPE_MOUSE,
	SPRITETYPE_SPRITE
};

// glfw

const static struct {
	int glfw_key;
	char* match_option;
} __glfw_key_associate_look[] = {
	{GLFW_KEY_0, "0"},
	{GLFW_KEY_1, "1"},
	{GLFW_KEY_2, "2"},
	{GLFW_KEY_3, "3"},
	{GLFW_KEY_4, "4"},
	{GLFW_KEY_5, "5"},
	{GLFW_KEY_6, "6"},
	{GLFW_KEY_7, "7"},
	{GLFW_KEY_8, "8"},
	{GLFW_KEY_9, "9"},
	{GLFW_KEY_SPACE, "space"},
	{GLFW_KEY_A, "a"},
	{GLFW_KEY_B, "b"},
	{GLFW_KEY_C, "c"},
	{GLFW_KEY_D, "d"},
	{GLFW_KEY_E, "e"},
	{GLFW_KEY_F, "f"},
	{GLFW_KEY_G, "g"},
	{GLFW_KEY_H, "h"},
	{GLFW_KEY_I, "i"},
	{GLFW_KEY_J, "j"},
	{GLFW_KEY_K, "k"},
	{GLFW_KEY_L, "l"},
	{GLFW_KEY_M, "m"},
	{GLFW_KEY_N, "n"},
	{GLFW_KEY_O, "o"},
	{GLFW_KEY_P, "p"},
	{GLFW_KEY_Q, "q"},
	{GLFW_KEY_R, "r"},
	{GLFW_KEY_S, "s"},
	{GLFW_KEY_T, "t"},
	{GLFW_KEY_U, "u"},
	{GLFW_KEY_V, "v"},
	{GLFW_KEY_W, "w"},
	{GLFW_KEY_X, "x"},
	{GLFW_KEY_Y, "y"},
	{GLFW_KEY_Z, "z"},
	{GLFW_KEY_ENTER, "enter"},
};

int lookup_glfw_key_from_block(char* keyoption);
