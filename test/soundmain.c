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

	unsigned long ahega_size = 0;
	char* ahega_filedata;
	read_file("ahega.mp3", &ahega_filedata, &ahega_size);

	printf("ahega.mp3\nsizeme: %ld\n", ahega_size);
	for (size_t i=0; i<30; ++i)
		printf("%c (%d), ", ahega_filedata[i], (unsigned int)ahega_filedata[i]);

	printf("\n");

	blocc_audio_init(&bam, 100);
	
	blocc_audio_import_filedata(&bam, "ahega", ahega_filedata, ahega_size);
	BloccSound* ahega_sound = blocc_audio_get_sound(&bam, "ahega");

	blocc_audio_play(&bam, ahega_sound);

	for (int i=0; i<10000; ++i)
	{
		blocc_audio_update(&bam);
		Pa_Sleep(1);
	}

	blocc_audio_release(&bam);
	return 0;
}
