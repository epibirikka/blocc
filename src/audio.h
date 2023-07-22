#pragma once

#include "bool.h"
#include "term.h"
#include "portaudio.h"
#include <sndfile.h>
#include <stdlib.h>

static int blocc_audio_output_callback(
			const void* input_buffer, void* output_buffer,
			unsigned long frames_buffer,
			const PaStreamCallbackTimeInfo* time_info,
			PaStreamCallbackFlags status_flags,
			void* unknown_user_data
		);

typedef struct {
	double sample_run_time;
	unsigned long phase;
	unsigned long phase_size;
	float *give;
} BloccAudioPhaseState;

typedef struct {
	char* name;
	char* filedata;
	unsigned long size;
	sf_count_t _vioff;

	float* samples;
	unsigned long frames;
	int channels;

	PaTime play_begin_time;
	bool playing;

} BloccSound;

typedef struct {
	PaStream* input_stream;
	PaStream* output_stream;
	BloccSound** sounds;
	unsigned long _currentfill;
	unsigned long maxsounds;

	BloccAudioPhaseState phase_state;
} BloccAudioManager;

bool blocc_audio_init(BloccAudioManager* bam, unsigned long loaded_sound_limit);
bool blocc_audio_release(BloccAudioManager* bam);
void blocc_audio_update(BloccAudioManager* bam);

void blocc_audio_import_filedata(BloccAudioManager* audio_manager, char* name, char* filedata, unsigned long size);
BloccSound* blocc_audio_get_sound(BloccAudioManager* audio_manager, char* name);
bool blocc_audio_play(BloccAudioManager* audio_manager, BloccSound* sound);
