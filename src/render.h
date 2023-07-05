#pragma once

#include "project.h"
#include "sprite.h"
#include "bool.h"

bool blocc_render_setup();
void blocc_render_loop(Project* project);

static const char* sprite_vertex_shader = 
	"#version 330 core\n"
	"layout (location = 0) in vec2 pos;\n"
	"uniform mat4 transform;\n"
	"void main()\n"
	"{\n"
	"	gl_Position = transform * vec4(pos.x, pos.y, 0.0, 1.0);\n"
	"}\n"
	"\0";

static const char* sprite_fragment_shader = 
	"#version 330 core\n"
	"out vec4 frag_color;\n"
	"void main()\n"
	"{\n"
	"	frag_color = vec4(1.0, 0.25, 0.0, 1.0);\n"
	"}\n"
	"\0";
