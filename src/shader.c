#include "shader.h"
#include "term.h"

#include <stdio.h>

#include "glad/glad.h"

bool is_shader_compiled(GLuint source_id)
{
	int success;
	char infoLog[512];

	glGetShaderiv(source_id, GL_COMPILE_STATUS, &success);

	if (!success)
	{
		char errorlog[1000];
		glGetShaderInfoLog(source_id, 1000, NULL, errorlog);

		fprintf(stderr, "failed to compile shader: %s\n", errorlog);

		char sourcelog[1000];
		glGetShaderSource(source_id, 1000, NULL, sourcelog);
		fprintf(stderr, "%s\n", sourcelog);
	}

	return success;
}

Shader* blocc_shader_new_compile(const char* vertex_source, const char* fragment_source)
{
	Shader* s = malloc(sizeof(Shader));
	
	GLuint vertex_shader_id = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vertex_shader_id, 1, &vertex_source, NULL);
	glCompileShader(vertex_shader_id);

	if (!is_shader_compiled(vertex_shader_id))
	{
		s->failed = TRUE;
		return s;
	}

	GLuint fragment_shader_id = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragment_shader_id, 1, &fragment_source, NULL);
	glCompileShader(fragment_shader_id);
	
	if (!is_shader_compiled(fragment_shader_id))
	{
		s->failed = TRUE;
		return s;
	}
	
	GLuint shader_program = glCreateProgram();
	glAttachShader(shader_program, vertex_shader_id);
	glAttachShader(shader_program, fragment_shader_id);
	glLinkProgram(shader_program);

	s->id = shader_program;

	glDeleteShader(vertex_shader_id);
	glDeleteShader(fragment_shader_id);

	printf("shader successfuly compiled! (so rare!)\n");

	return s;
}

GLuint blocc_shader_get_uniform_location(Shader* shader, char* name)
{
	GLuint loc = glGetUniformLocation(shader->id, name);

	if (loc == -1)
		fprintf(stderr, "%s no such uniform as %s\n", TERM_ERROR("uniform location"), name);

	return loc;
}

void blocc_shader_set_matrix4(Shader *shader, char* name, mat4 mat4)
{
	GLuint location = blocc_shader_get_uniform_location(shader, name);
	if (location == -1) return;

	glUniformMatrix4fv(location, 1, GL_FALSE, *mat4);
}

void blocc_shader_set_int(Shader *shader, char* name, int value)
{
	GLuint location = blocc_shader_get_uniform_location(shader, name);
	if (location == -1) return;

	glUniform1i(location, value);
}
