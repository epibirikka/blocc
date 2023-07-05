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

bool blocc_render_window_setup(BloccRenderGL* brgl)
{
	if (!glfwInit())
	{
		perror(TERM_ERROR("failed to init glfw"));
		return FALSE;
	}

	brgl->main_window = glfwCreateWindow(480, 360, "blocc - project", NULL, NULL);

	if (brgl->main_window == NULL)
	{
		perror(TERM_ERROR("failed to create window"));
		return FALSE;
	}

	glfwMakeContextCurrent(brgl->main_window);

	glfwSetFramebufferSizeCallback(brgl->main_window, glfw_size_callback);

	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
	{
		perror(TERM_ERROR("failed to initalize glad"));
		return FALSE;
	}
	

	return TRUE;
}

BloccRenderGL* blocc_render_setup()
{
	BloccRenderGL* brgl = malloc(sizeof(BloccRenderGL));
	brgl->main_window = NULL;
	brgl->failed_init = FALSE;

	if (!blocc_render_window_setup(brgl))
	{
		return NULL;
	}

	brgl->sprite_rect_shader = blocc_shader_new_compile(sprite_vertex_shader, sprite_fragment_shader);

	glGenBuffers(1, &brgl->sprite_vbo);
	glBindBuffer(GL_ARRAY_BUFFER, brgl->sprite_vbo);

	glBufferData(GL_ARRAY_BUFFER, sizeof(sprite_vertices), sprite_vertices, GL_STATIC_DRAW);

	glGenVertexArrays(1, &brgl->sprite_vao);
	glBindVertexArray(brgl->sprite_vao);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);

	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);

	return brgl;
}

void blocc_render_loop(BloccRenderGL* brgl, Project* project)
{
	if (brgl == NULL)
	{
		perror(TERM_ERROR("no brgl given, attempted to loop"));
		return;
	}

	if (brgl->main_window == NULL)
	{
		perror(TERM_ERROR("main_window null, attempted to loop"));
		return;
	}

	while (!glfwWindowShouldClose(brgl->main_window))
	{
		glClearColor(1, 1, 1, 1);
		glClear(GL_COLOR_BUFFER_BIT);

		glUseProgram(brgl->sprite_rect_shader->id);

		mat4 mat4 = mat_init();
		glm_rotate(mat4, glfwGetTime(), (vec3){0, 0, 1});

		blocc_shader_set_matrix4(brgl->sprite_rect_shader, "transform", mat4);

		int a = project->sprites[1].costumes[0].texture_id;

		glActiveTexture(GL_TEXTURE0);
		blocc_shader_set_int(brgl->sprite_rect_shader, "e_texture", a);

		glBindVertexArray(brgl->sprite_vao);
		glDrawArrays(GL_TRIANGLES, 0, 6);

		glfwSwapBuffers(brgl->main_window);
		glfwPollEvents();
	}
}
