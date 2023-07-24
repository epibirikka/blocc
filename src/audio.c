
#include "bool.h"
#include "stdio.h"
#include "portaudio.h"
#include <math.h>
#include <sndfile.h>
#include <stdlib.h>
#include <string.h>
#include "audio.h"
#include "term.h"
#include "misc.h"

#define SAMPLE_RATE (44100)
#define FRAMES_BUFFER (1024)

#define PA_ERROR(errcode, error)\
	fprintf(stderr, "%s %s: %s\n", TERM_ERROR("portaudio error"), error, Pa_GetErrorText(errcode));


static int blocc_audio_output_callback(
			const void* input_buffer, void* output_buffer,
			unsigned long frames_buffer,
			const PaStreamCallbackTimeInfo* time_info,
			PaStreamCallbackFlags status_flags,
			void* unknown_user_data
		)
{
	BloccAudioPhaseState* audiostate = (BloccAudioPhaseState*)unknown_user_data;
	float* out = (float*)output_buffer;

	BloccSound** sounds = *audiostate->sounds;

	if (sounds != NULL)
	{
		for (size_t i=0; i<audiostate->wavestate_size; ++i)
		{
			audiostate->wavestate[i] = 0;
		}

		for (size_t i=0; i<audiostate->_currentfill; ++i)
		{
			BloccSound* sound = sounds[i];

			if (sound == NULL) continue;
			if (!sound->playing) continue;

			// TODO: should this thing deal with sounds with different sample rates?

			// in scratch, the only effects it has to deal with are:
			//
			// - [] stereo panning
			// - [] sound pitch

			long double sound_current_time = (time_info->currentTime - sound->play_begin_time);

			for (size_t j=0; j<audiostate->wavestate_size; ++j)
			{
				long frames_by_channel = sound->frames * sound->channels;
				long sample_index = j + (long)sound_current_time * (sound->sample_rate * sound->channels);

				if (sample_index >= frames_by_channel-1)
					break;

				long wave_index = (j + sound->phase_start_offset) % audiostate->wavestate_size;
				// sounds always start at a phase and this resolves the cutoff

				if (wave_index >= audiostate->wavestate_size)
					break;

				float current_value = audiostate->wavestate[wave_index];
				float sample_value = sound->samples[sample_index] * sound->volume;

				audiostate->wavestate[wave_index] = current_value + ((sample_value - current_value) * 0.5);
			}
		}
	}

	for (unsigned long j=0; j<frames_buffer; ++j)
	{
		for (int i=0; i<2; ++i)
		{
			*out++ = audiostate->wavestate[audiostate->wavephase];

			if (++audiostate->wavephase >= audiostate->wavestate_size)
			{
				audiostate->wavephase = 0;
			}
		}
	}

	return paContinue;
}

bool blocc_audio_init(BloccAudioManager* bam)
{
	PaError pa_init_status = Pa_Initialize();
	
	if (pa_init_status != paNoError)
	{
		PA_ERROR(pa_init_status, "failed to initalize");
		return FALSE;
	}

	if (bam != NULL)
	{

		PaDeviceIndex output_index = Pa_GetDefaultOutputDevice();
		PaDeviceIndex input_index = Pa_GetDefaultInputDevice();

		const PaDeviceInfo* output_device = Pa_GetDeviceInfo(output_index);
		const PaDeviceInfo* input_device = Pa_GetDeviceInfo(input_index);

		if (output_device == NULL)
			printf("no default device!\n");
		else
			printf("-- default output device: %s %d %f\n", output_device->name, output_device->maxOutputChannels, output_device->defaultSampleRate);

		if (input_device == NULL)
			printf("no input device!\n");
		else
			printf("-- default input device: %s %d %f\n", input_device->name, input_device->maxOutputChannels, input_device->defaultSampleRate);

		PaStreamParameters output_parameters;
		output_parameters.device = output_index;
		output_parameters.channelCount = 2;
		output_parameters.sampleFormat = paFloat32;
		output_parameters.suggestedLatency = output_device->defaultLowOutputLatency;
		output_parameters.hostApiSpecificStreamInfo = NULL;


		// NOTE: don't initalize phase structs after opening streams!
		
		bam->maxsounds = 0;
		bam->sounds = NULL;

		bam->phase_state.wavephase = 0;
		bam->phase_state.wavestate_size = SAMPLE_RATE * output_parameters.channelCount;
		bam->phase_state.wavestate = malloc(sizeof(float) * bam->phase_state.wavestate_size);
		bam->phase_state.sounds = &bam->sounds;

		bam->phase_state._currentfill = 0;
		bam->_currentfill = 0;

		PaStreamParameters input_parameters;

		PaError pa_stream_status = Pa_OpenStream(&bam->output_stream, NULL, &output_parameters, SAMPLE_RATE,
				FRAMES_BUFFER, paClipOff, blocc_audio_output_callback, &bam->phase_state);

		if (pa_stream_status != paNoError)
		{
			PA_ERROR(pa_stream_status, "failed to open output stream");
		}

		PaError pa_stream_start_status = Pa_StartStream(bam->output_stream);

		if (pa_stream_start_status != paNoError)
		{
			PA_ERROR(pa_stream_start_status, "failed to start output stream");
		}
	}

	return TRUE;
}

void blocc_audio_allocate_sounds(BloccAudioManager* bam, unsigned long sounds_length)
{
	if (bam == NULL) return;
	if (sounds_length <= 0) return;

	if (bam->sounds)
	{
		// for (size_t i=0; i<)
		free(bam->sounds);
	}

	bam->maxsounds = sounds_length;
	bam->sounds = malloc(sizeof(BloccSound*) * bam->maxsounds);
	bam->_currentfill = 0;
	bam->phase_state._currentfill = 0;
}

bool blocc_audio_release(BloccAudioManager* bam)
{
	if (bam != NULL)
	{
		if (bam->output_stream != NULL)
		{
			PaError pa_stop_status = Pa_StopStream(bam->output_stream);

			if (pa_stop_status != paNoError)
			{
				PA_ERROR(pa_stop_status, "failed to stop stream");
			}
		}

		free(bam->sounds);
		free(bam->phase_state.wavestate);
	}


	PaError pa_terminate_status = Pa_Terminate();

	if (pa_terminate_status != paNoError)
	{
		PA_ERROR(pa_terminate_status, "failed to terminate");
		return FALSE;
	}

	return TRUE;
}


bool blocc_audio_play(BloccAudioManager* audio_manager, BloccSound* sound)
{
	if (audio_manager == NULL || audio_manager->output_stream == NULL || !Pa_IsStreamActive(audio_manager->output_stream)) return FALSE;
	if (sound == NULL) return FALSE;

	sound->playing = TRUE;
	sound->play_begin_time = Pa_GetStreamTime(audio_manager->output_stream);
	sound->phase_start_offset = audio_manager->phase_state.wavephase;

	// printf("phase_start_offset at: %lu\n", sound->phase_start_offset);

	return TRUE;
}

/* functors are first class :grin: */

static sf_count_t PRIVATE_vio_len(void* user_data)
{
	return ((BloccSound*)user_data)->size;
}

static sf_count_t PRIVATE_vio_tell(void* user_data)
{
	return ((BloccSound*)user_data)->_vioff;
}

static sf_count_t PRIVATE_vio_read(void* ptr, sf_count_t length, void* user_data)
{
	BloccSound* sound = ((BloccSound*)user_data);

	if (sound == NULL)
		return 0;

	if (sound->_vioff + length > sound->size)
	{
		length = sound->size - sound->_vioff;
	}

	if (length > 0)
	{
		memcpy(ptr, sound->filedata + sound->_vioff, length);
	}

	sound->_vioff += length;

	return length;
}

static sf_count_t PRIVATE_vio_seek(sf_count_t offset, int whence, void* user_data)
{
	BloccSound* sound = ((BloccSound*)user_data);

	sf_count_t npos = 0;

	switch (whence)
	{
		case SEEK_SET:
			npos = offset;
			break;
		case SEEK_CUR:
			npos = sound->_vioff + offset;
			break;
		case SEEK_END:
			npos = sound->size + offset;
			break;
	}

	sound->_vioff = npos;
	return sound->_vioff;
}

static sf_count_t PRIVATE_vio_write(const void *ptr, sf_count_t length, void* user_data)
{
	return 0;
}

BloccSound* blocc_audio_import_filedata(BloccAudioManager* audio_manager, char* name, char* filedata, unsigned long size)
{

	SF_VIRTUAL_IO virtual_io;
	virtual_io.read = PRIVATE_vio_read;
	virtual_io.write = PRIVATE_vio_write;
	virtual_io.tell = PRIVATE_vio_tell;
	virtual_io.seek = PRIVATE_vio_seek;
	virtual_io.get_filelen = PRIVATE_vio_len;
	
	BloccSound* soundhandler = malloc(sizeof(BloccSound));
	soundhandler->name = name;
	soundhandler->_vioff = 0;
	soundhandler->size = size;
	soundhandler->filedata = filedata;
	soundhandler->playing = FALSE;
	soundhandler->speed = 1;
	soundhandler->panning = 0;

	SF_INFO info;
	memset(&info, 0, sizeof(info));

	SNDFILE* sndfile = sf_open_virtual(&virtual_io, SFM_READ, &info, soundhandler);

	if (sndfile == NULL)
	{
		int err = sf_error(NULL);
		fprintf(stderr, "%s failed to load sound by %lu bytes - %s\n", TERM_ERROR("audio manager"), size, sf_error_number(err));
		sf_close(sndfile);
		return NULL;
	}
	else
	{
		unsigned long frames = info.frames;
		int channels = info.channels;

		float* samples = malloc(sizeof(float) * ((frames * channels) + 1));

		sf_readf_float(sndfile, samples, (frames * channels));

		soundhandler->frames = frames;
		soundhandler->channels = channels;
		soundhandler->samples = samples;
		soundhandler->sample_rate = info.samplerate;
		soundhandler->timelength = (long double)frames / info.samplerate;
		soundhandler->volume = 1;

		// printf("loaded sound %s, timelength: %.4Lfs, (%lu bytes): frames: %ld, sample: %d, channels: %d\n", name, soundhandler->timelength, size, info.frames, info.samplerate, info.channels);

	}

	sf_close(sndfile);

	if (audio_manager->_currentfill >= audio_manager->maxsounds)
	{
		fprintf(stderr, "%s overloaded sounds, only %lu sounds.\n", TERM_ERROR("audio manager"), audio_manager->maxsounds);
	}
	else
	{
		audio_manager->sounds[audio_manager->_currentfill++] = soundhandler;
		audio_manager->phase_state._currentfill = audio_manager->_currentfill;
		return soundhandler;
	}

	return NULL;
}
