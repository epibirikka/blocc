#pragma once

#include "project.h"
#include "sprite.h"

#include <GLFW/glfw3.h>
#include "shader.h"

#define mat_init() { \
		{ 1.0f, 0.0f, 0.0f, 0.0f }, \
		{ 0.0f, 1.0f, 0.0f, 0.0f }, \
		{ 0.0f, 0.0f, 1.0f, 0.0f }, \
		{ 0.0f, 0.0f, 0.0f, 1.0f }, \
	 }

static const char* sprite_vertex_shader = 
	"#version 330 core\n"
	"layout (location = 0) in vec3 pos;\n"
	"layout (location = 1) in vec2 in_tex_pos;\n"
	"uniform mat4 transform;\n"
	"out vec2 tex_pos;\n"
	"void main()\n"
	"{\n"
	"	gl_Position = transform * vec4(pos.x, pos.y, pos.z, 1.0);\n"
	"	tex_pos = in_tex_pos;\n"
	"}\n"
	"\0";

static const char* sprite_fragment_shader = 
	"#version 330 core\n"
	"out vec4 frag_color;\n"
	"uniform sampler2D e_texture;\n"
	"in vec2 tex_pos;\n"
	"void main()\n"
	"{\n"
	"	vec4 texcolor = texture(e_texture, tex_pos);\n"
	"	frag_color = texcolor;\n"
	"}\n"
	"\0";

typedef struct
{
	bool failed_init;
	GLFWwindow* main_window;
	Shader* sprite_rect_shader;
	GLuint sprite_vbo;
	GLuint sprite_vao;
} BloccRenderGL;

BloccRenderGL* blocc_render_setup();
void blocc_render_loop(BloccRenderGL* brgl, Project* project);

