
#include "bool.h"
#include "stdio.h"
#include "portaudio.h"
#include <math.h>
#include <sndfile.h>
#include <stdlib.h>
#include <string.h>
#include "audio.h"
#include "term.h"

#define SAMPLE_RATE (44100)
#define FRAMES_BUFFER (64)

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

	if (audiostate->give == NULL)
		return paContinue;

	for (unsigned long j=0; j<frames_buffer; ++j)
	{
		for (int i=0; i<2; ++i)
		{
			// no
			*out++ = audiostate->give[audiostate->phase] * 0.25;

			audiostate->phase++;

			if (audiostate->phase >= audiostate->phase_size)
			{
				audiostate->phase = 0;
			}
		}
	}

	audiostate->sample_run_time = time_info->currentTime;

	return paContinue;
}

bool blocc_audio_init(BloccAudioManager* bam, unsigned long loaded_sound_limit)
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
		
		bam->maxsounds = loaded_sound_limit;
		bam->sounds = malloc(sizeof(BloccSound*) * bam->maxsounds);

		bam->phase_state.phase_size = SAMPLE_RATE * output_parameters.channelCount;
		bam->phase_state.give = malloc(sizeof(float) * bam->phase_state.phase_size);
		bam->phase_state.phase = 0;
		bam->phase_state.sample_run_time = 0;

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
		free(bam->phase_state.give);
	}


	PaError pa_terminate_status = Pa_Terminate();

	if (pa_terminate_status != paNoError)
	{
		PA_ERROR(pa_terminate_status, "failed to terminate");
		return FALSE;
	}

	return TRUE;
}


BloccSound* blocc_audio_get_sound(BloccAudioManager* audio_manager, char* name)
{
	if (audio_manager == NULL) return NULL;

	for (size_t i=0; i<audio_manager->_currentfill; ++i)
	{
		BloccSound* sound = audio_manager->sounds[i];

		if (sound == NULL || sound->name == NULL || strcmp(name, sound->name))
		{
			continue;
		}

		return sound;
	}

	return NULL;
}

bool blocc_audio_play(BloccAudioManager* audio_manager, BloccSound* sound)
{
	if (audio_manager == NULL || audio_manager->output_stream == NULL || !Pa_IsStreamActive(audio_manager->output_stream)) return FALSE;
	if (sound == NULL) return FALSE;

	sound->playing = TRUE;
	sound->play_begin_time = Pa_GetStreamTime(audio_manager->output_stream);

	return TRUE;
}

void blocc_audio_update(BloccAudioManager* bam)
{
	if (bam == NULL) return;

	for (size_t i=0; i<bam->_currentfill; ++i)
	{
		BloccSound* sound = bam->sounds[i];

		if (sound == NULL || !sound->playing)
			continue;

		double current_sound_time = bam->phase_state.sample_run_time - sound->play_begin_time;
		unsigned long frame = (current_sound_time * SAMPLE_RATE);
		printf("%.3fs - frame: %lu\n", current_sound_time, frame);

		for (size_t s=0; s<bam->phase_state.phase_size; ++s)
		{
			bam->phase_state.give[s] = sound->samples[frame + s];
		}

		break;
	}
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

void blocc_audio_import_filedata(BloccAudioManager* audio_manager, char* name, char* filedata, unsigned long size)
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

	SF_INFO info;
	memset(&info, 0, sizeof(info));

	SNDFILE* sndfile = sf_open_virtual(&virtual_io, SFM_READ, &info, soundhandler);

	if (sndfile == NULL)
	{
		int err = sf_error(NULL);
		fprintf(stderr, "%s failed to load sound by %lu bytes - %s\n", TERM_ERROR("audio manager"), size, sf_error_number(err));
		sf_close(sndfile);
		return;
	}
	else
	{
		printf("loaded sound, %s (%lu bytes): frames: %ld, sample: %d, channels: %d\n", name, size, info.frames, info.samplerate, info.channels);

		unsigned long frames = info.frames;
		int channels = info.channels;

		float* samples = malloc(sizeof(float) * ((frames * channels) + 1));

		sf_readf_float(sndfile, samples, (frames * channels));
	}

	sf_close(sndfile);

	if (audio_manager->_currentfill >= audio_manager->maxsounds)
	{
		fprintf(stderr, "%s overloaded sounds, only %lu sounds.\n", TERM_ERROR("audio manager"), audio_manager->maxsounds);
	}
	else
	{
		audio_manager->sounds[audio_manager->_currentfill++] = soundhandler;
	}

	return;
}
