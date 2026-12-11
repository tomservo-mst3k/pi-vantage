/*
 * audio.h - SEAL 1.07 compatible API for VAntAGE on Linux / Raspberry Pi.
 *
 * Only the subset VAntAGE uses is provided. Voices are mixed in software
 * (seal_sdl.c) from the wave data buffers directly, so AWriteAudioData()
 * is a no-op and changes to lpData are heard immediately - which is how
 * VAntAGE's streams and Namco wavetable updates expect "DMA memory" to act.
 */
#ifndef _VT_AUDIO_H_
#define _VT_AUDIO_H_

#include <stdint.h>

typedef uint8_t  BYTE;
typedef uint16_t WORD;
typedef uint32_t DWORD;
typedef int32_t  LONG;
typedef int      BOOL;
typedef unsigned int UINT;
typedef BYTE    *LPBYTE;
typedef LONG    *LPLONG;
typedef BOOL    *LPBOOL;

#define AUDIO_FORMAT_8BITS   0x0000
#define AUDIO_FORMAT_16BITS  0x0001
#define AUDIO_FORMAT_LOOP    0x0010
#define AUDIO_FORMAT_BIDILOOP 0x0020
#define AUDIO_FORMAT_MONO    0x0000
#define AUDIO_FORMAT_STEREO  0x0100

#define AUDIO_ERROR_NONE     0
#define AUDIO_ERROR_NODEVICE 2
#define AUDIO_ERROR_NOMEMORY 6

#define AUDIO_MIXER_MASTER_VOLUME 1

typedef struct
{
   UINT nDeviceId;
   WORD wFormat;
   WORD nSampleRate;
} AUDIOINFO, *LPAUDIOINFO;

typedef struct
{
   LPBYTE lpData;
   DWORD  dwHandle;
   DWORD  dwLength;      /* bytes */
   DWORD  dwLoopStart;   /* samples */
   DWORD  dwLoopEnd;     /* samples */
   WORD   nSampleRate;
   WORD   wFormat;
} AUDIOWAVE, *LPAUDIOWAVE;

typedef int HAC, *LPHAC;

UINT AInitialize(void);
UINT AOpenAudio(LPAUDIOINFO lpInfo);
UINT ACloseAudio(void);
UINT AOpenVoices(UINT nVoices);
UINT ACloseVoices(void);
UINT AUpdateAudio(void);
UINT AUpdateAudioEx(UINT nSamples);
UINT ASetAudioMixerValue(UINT nChannel, UINT nValue);
UINT ACreateAudioVoice(LPHAC lphVoice);
UINT ADestroyAudioVoice(HAC hVoice);
UINT ACreateAudioData(LPAUDIOWAVE lpWave);
UINT ADestroyAudioData(LPAUDIOWAVE lpWave);
UINT AWriteAudioData(LPAUDIOWAVE lpWave, DWORD dwOffset, UINT nCount);
UINT APrimeVoice(HAC hVoice, LPAUDIOWAVE lpWave);
UINT APlayVoice(HAC hVoice, LPAUDIOWAVE lpWave);
UINT AStartVoice(HAC hVoice);
UINT AStopVoice(HAC hVoice);
UINT AGetVoicePosition(HAC hVoice, LPLONG lpdwPosition);
UINT ASetVoicePosition(HAC hVoice, LONG dwPosition);
UINT AGetVoiceStatus(HAC hVoice, LPBOOL lpnStatus);
UINT ASetVoiceFrequency(HAC hVoice, LONG dwFrequency);
UINT ASetVoiceVolume(HAC hVoice, UINT nVolume);
UINT ASetVoicePanning(HAC hVoice, UINT nPanning);

#endif
