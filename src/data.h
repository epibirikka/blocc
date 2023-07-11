#pragma once

// welcome to c,
// not only you should handle pointers and think in procedural programming,
// but to hardcode 2 minute mp3 files by hand.
//
// but the tradeoff would be performance instead of comparing strings slow with strcmp();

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
	// gonna try simplify this block to having just a menu, how did this happen?
	OPCODE_SENSING_KEYPRESSED,
	OPCODE_SENSING_KEYOPTIONS,
	// also this?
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

enum BloccOpcode lookup_blocc_opcode(char* opcode_id);
