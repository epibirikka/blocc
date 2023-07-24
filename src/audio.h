#pragma once

#include "bool.h"
#include "term.h"
#include "portaudio.h"
#include <sndfile.h>
#include <stdlib.h>

typedef struct {
	char* name;
	char* filedata;
	long double timelength;

	unsigned long size;
	sf_count_t _vioff;

	float* samples;
	unsigned long frames;
	int channels;

	unsigned long phase_start_offset;
	unsigned long sample_rate;

	PaTime play_begin_time;
	bool playing;
	bool finished;

	float panning; // thread eval: divide by 100
	float speed; // thread eval: 120 is the baseline to calculate
	float volume;
} BloccSound;

typedef struct {
	float* wavestate;
	unsigned long wavestate_size;
	unsigned long _currentfill;
	unsigned long wavephase;
	BloccSound*** sounds;
} BloccAudioPhaseState;

typedef struct {
	PaStream* input_stream;
	PaStream* output_stream;
	BloccSound** sounds;
	unsigned long _currentfill;
	unsigned long maxsounds;

	BloccAudioPhaseState phase_state;
} BloccAudioManager;

bool blocc_audio_init(BloccAudioManager* bam);
void blocc_audio_allocate_sounds(BloccAudioManager* bam, unsigned long sounds_length);
bool blocc_audio_release(BloccAudioManager* bam);

BloccSound* blocc_audio_import_filedata(BloccAudioManager* audio_manager, char* name, char* filedata, unsigned long size);
bool blocc_audio_play(BloccAudioManager* audio_manager, BloccSound* sound);
