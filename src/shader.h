#pragma once

#include "bool.h"

#include "glad/glad.h"
#include <stdlib.h>

#include <cglm/cglm.h>
#include <cglm/call.h>

typedef struct {
	bool failed;
	GLuint id; // program
} Shader;


bool is_shader_compiled(GLuint shader_id);
Shader* blocc_shader_new_compile(const char* vertex_source, const char* fragment_source);

GLuint blocc_shader_get_uniform_location(Shader* shader, char* name);

void blocc_shader_set_matrix4(Shader *shader, char* name, mat4 mat4)
{
	GLuint location = blocc_shader_get_uniform_location(shader, name);
	if (location == -1) return;

	glUniformMatrix4fv(location, 1, GL_FALSE, *mat4);
}
