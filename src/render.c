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

	brgl->main_window = glfwCreateWindow(1133, 850, "blocc - project", NULL, NULL);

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

	glUseProgram(brgl->sprite_rect_shader->id);
	blocc_shader_set_int(brgl->sprite_rect_shader, "e_texture", 0);

	return brgl;
}

void blocc_project_render(BloccRenderGL* brgl, Project* project)
{
	// pen
	// stamping is considered
	
	// sprites and clones
	glUseProgram(brgl->sprite_rect_shader->id);

	for (int i=0; i<project->sprite_size; ++i)
	{
		Sprite* sprite = project->sprites[i];

		if (sprite == NULL || sprite->costumes == NULL)
		{
			continue;
		}

		if (!sprite->visible)
		{
			continue;
		}

		Costume* costume;

		if ((sprite->costume_index >= 0 && sprite->costume_index < sprite->costume_size))
		{
			costume = &sprite->costumes[sprite->costume_index];
		}

		if (costume == NULL || costume->texture_id < 0)
		{
			printf("%s %d\n", sprite->name, sprite->costume_size);
			continue;
		}

		mat4 mat4 = mat_init();
		float sprite_size_percentage = sprite->size * 0.01;

		glm_translate(mat4, (vec3){sprite->x / (project->width * 0.5), sprite->y / (project->height * 0.5), sprite->layer * 0.0001});
		glm_scale(mat4, (vec3){(sprite_size_percentage * costume->width) / (project->width * 2), (sprite_size_percentage * costume->height) / (project->height * 2), 1});

		switch (sprite->rotation_style)
		{
			case ROTATE_ALL_AROUND:
				glm_rotate(mat4, (M_PI * 0.5) - blocc_sprite_get_radians(sprite), (vec3){0, 0, 1});
				break;
			case ROTATE_LEFT_RIGHT:
				break;
			case ROTATE_NONE:
				break;
		}

		blocc_shader_set_matrix4(brgl->sprite_rect_shader, "transform", mat4);

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, costume->texture_id);

		glBindVertexArray(brgl->sprite_vao);

		glDrawArrays(GL_TRIANGLES, 0, 6);
	}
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

	project->thread_relate.window = brgl->main_window;

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glfwSwapInterval(0);

	while (!glfwWindowShouldClose(brgl->main_window))
	{
		glClearColor(1, 1, 1, 1);
		glClear(GL_COLOR_BUFFER_BIT);

		blocc_project_render(brgl, project);
		blocc_project_run_tick(project);

		glfwSwapBuffers(brgl->main_window);
		glfwPollEvents();
	}
}
