#include <stdio.h>
#include "audio.h"

#include <sndfile.h>

void read_file(char* name, char** ret_data, unsigned long* ret_size)
{
	FILE* f = fopen(name, "rb");

	if (f == NULL)
		return;

	unsigned long size = 0;

	fseek(f, 0, SEEK_END);
	size = ftell(f);
	fseek(f, 0, SEEK_SET);

	char* data = malloc(sizeof(char) * (size + 1));
	fread(data, size, 1, f);

	*ret_size = size;
	*ret_data = data;

	fclose(f);
}

int main()
{
	BloccAudioManager bam;
	blocc_audio_init(&bam, 100);

	unsigned long ahega_size = 0;
	char* ahega_filedata;
	read_file("ahega.mp3", &ahega_filedata, &ahega_size);
	
	BloccSound* ahega_sound = blocc_audio_import_filedata(&bam, "ahega", ahega_filedata, ahega_size);

	unsigned long pan_size = 0;
	char* pan_filedata;
	read_file("pan.mp3", &pan_filedata, &pan_size);
	
	BloccSound* pan_sound = blocc_audio_import_filedata(&bam, "pan", pan_filedata, pan_size);

	Pa_Sleep(300);
	blocc_audio_play(&bam, ahega_sound);

	for (int i=0; i<100; ++i)
	{
		blocc_audio_play(&bam, pan_sound);
		Pa_Sleep(330 * 4);
	}

	blocc_audio_release(&bam);
	return 0;
}
