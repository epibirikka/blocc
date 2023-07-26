#include <portaudio.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "audio.h"
#include "sprite.h"
#include "project.h"
#include "reader.h"
#include "term.h"
#include "variable.h"
#include "shader.h"
#include "render.h"
#include "code.h"
#include "thread.h"

#include <getopt.h>

#ifdef PORT_WINDOWS
#elif PORT_UNIX


#endif

static struct option opt_long_options[] = {
	{"impatient", no_argument, NULL, 0},

};

int main(int arglength, char** argv)
{
	if (arglength <= 1)
	{
#if PORT_WINDOWS
		char* compiled_specification_notice = "running windows";
#elif PORT_UNIX
		char* compiled_specification_notice = "running unix";
#else
		char* compiled_specification_notice = "unspecified platform";
#endif

		printf(
			"%s---------------- blocc ---------------%s\n"
			"%sscratch interpreter native for opengl made in c%s\n"
			"(%s, by a bored programmer)\n\n"
			"%susage:%s\n"
			"online example: blocc [project id]\n"
			"offline example: blocc [project sb3 filename]\n\n"
			"%sparameters%s:\n"

			"-- [project id] [project sb3 filename]\nObviously loads any project with this parameter.\nUse [project id] to cache download projects online, or [project sb3 filename] to run a project offline.\n"

			"\n"

			"%soptional flags%s:\n"
			"--fullscreen -f\nWell... toggles fullscreen?\n"
			"\n"

			"--fencing\nEnable sprites to go beyond the stage dimensions\n"
			"\n"

			"--fps [frame rate]\nSet project framerate from just 30fps, setting to zero will depend on how fast your computer can run.\n(Some games or projects aren't dynamic on other framerates.)\n"
			"\n"

			"--infiniteclones\nEnable sprites to have unlimited clones. (may be less perfomant)\n"
			"\n"

			"--impatient -i\nEnable turbo mode (can be toggled Shift+Flag at the green flag menu)\n"
			"\n"

			"--debugmenu\nEnable a menu about measuring very technical details.\n"
			"\n"

			"--controlmenu \nEnable green flag menu user interface.\n"
			"\n"

			"--console -c\nRun project for terminal only, useful for making analytic-driven applications.\n(Obviously as there's no screen, some sensing blocks don't work here.)\n"
			"\n"

			"\n",
		
			TERM_MODE("3"),
			TERM_MODE("0"),
			TERM_MODE("1"),
			TERM_MODE("0"),
			compiled_specification_notice,
			TERM_MODE("1"),
			TERM_MODE("0"),
			TERM_MODE("1"),
			TERM_MODE("0"),
			TERM_MODE("1"),
			TERM_MODE("0")
		);

		return 1;
	}

	BloccRenderGL* brgl = blocc_render_setup();

	if (brgl == NULL)
	{
		perror(TERM_ERROR("blocc_render_setup failed"));
		return 1;
	}

	BloccReader reader = blocc_read_file(argv[1]);

	if (reader.failed)
	{
		perror(TERM_ERROR("reader failure"));
		blocc_finish_read(&reader);
		return 1;
	}

	Project project;

	blocc_project_parse(&reader, &project);
	blocc_finish_read(&reader);

	if (project.failed)
	{
		fprintf(stderr, "%s\n", TERM_ERROR("parsing failure"));
		return 1;
	}

	printf("%s[running opengl version %s]%s\n", TERM_MODE("1;33"), glGetString(GL_VERSION),TERM_MODE("0"));

	BloccAudioManager bam;
	blocc_audio_init(&bam);

	printf("%s[running portaudio version %s]%s\n", TERM_MODE("1;33"), Pa_GetVersionText(), TERM_MODE("0"));
	blocc_project_link_audio_manager(&bam, &project);

	// system("clear"); // bad :P
	
	blocc_project_init(&project);
	blocc_render_loop(brgl, &project);

	blocc_audio_release(&bam);
}
