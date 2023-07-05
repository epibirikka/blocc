#include "render.h"
#include "shader.h"
#include "sprite.h"
#include "term.h"
#include <stdio.h>

#include "glad/glad.h"
#include "GLFW/glfw3.h"

void glfw_error_callback(int error, char* description)
{
	fprintf(stderr, "%s %s\n", TERM_ERROR("glfw error"), description);
}

void glfw_size_callback(GLFWwindow* window, int width, int height)
{
	glViewport(0, 0, width, height);
}

static GLFWwindow* main_window;

bool blocc_render_window_setup()
{
	if (!glfwInit())
	{
		perror(TERM_ERROR("failed to init glfw"));
		return FALSE;
	}

	main_window = glfwCreateWindow(480, 360, "blocc - project", NULL, NULL);

	if (main_window == NULL)
	{
		perror(TERM_ERROR("failed to create window"));
		return FALSE;
	}

	glfwMakeContextCurrent(main_window);

	glfwSetFramebufferSizeCallback(main_window, glfw_size_callback);

	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
	{
		perror(TERM_ERROR("failed to initalize glad"));
		return FALSE;
	}
	

	return TRUE;
}

static Shader* sprite_rect_shader;
static GLuint sprite_vbo;
static GLuint sprite_vao;

bool blocc_render_setup()
{
	if (!blocc_render_window_setup())
	{
		return FALSE;
	}

	sprite_rect_shader = blocc_shader_new_compile(sprite_vertex_shader, sprite_fragment_shader);

	glGenBuffers(1, &sprite_vbo);
	glBindBuffer(GL_ARRAY_BUFFER, sprite_vbo);

	glBufferData(GL_ARRAY_BUFFER, sizeof(sprite_vertices), sprite_vertices, GL_STATIC_DRAW);

	glGenVertexArrays(1, &sprite_vao);
	glBindVertexArray(sprite_vao);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), (void*)0);
	glEnableVertexAttribArray(0);

	return TRUE;
}

void blocc_render_loop(Project* project)
{
	if (main_window == NULL)
	{
		perror(TERM_ERROR("main_window is NULL, attempted to loop"));
		return;
	}

	while (!glfwWindowShouldClose(main_window))
	{
		glClearColor(1, 1, 1, 1);
		glClear(GL_COLOR_BUFFER_BIT);

		glUseProgram(sprite_rect_shader->id);
		glBindVertexArray(sprite_vao);
		glDrawArrays(GL_TRIANGLES, 0, 6);

		glfwSwapBuffers(main_window);
		glfwPollEvents();
	}
}
