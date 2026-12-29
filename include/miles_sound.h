#ifndef MILES_SOUND_H
#define MILES_SOUND_H
// The functions of the Miles Sound System (mss32.dll) and of Bink's sound setup that src/sound.cpp calls. No SDK headers are used; these are
// declared from the imports of the game. The handle types are in sound.h.
typedef unsigned long HPROENUM;

struct AILSOUNDINFO {
    int format;
    const void* data_ptr;
    unsigned long data_len;
    unsigned long rate;
    int bits;
    int channels;
    unsigned long samples;
    unsigned long block_size;
    const void* initial_ptr;
};

typedef void(__stdcall* AILSAMPLECB)(HSAMPLE sample);
typedef void(__stdcall* AIL3DSAMPLECB)(H3DSAMPLE sample);

#define MSSAPI extern "C" __declspec(dllimport)
MSSAPI char* __stdcall AIL_set_redist_directory(const char* dir);
MSSAPI int __stdcall AIL_startup(void);
MSSAPI void __stdcall AIL_shutdown(void);
MSSAPI HWND __stdcall AIL_HWND(void);
MSSAPI int __stdcall AIL_set_DirectSound_HWND(HDIGDRIVER driver, HWND window);
MSSAPI HDIGDRIVER __stdcall AIL_open_digital_driver(unsigned long rate, int bits, int channels, unsigned long flags);
MSSAPI void __stdcall AIL_close_digital_driver(HDIGDRIVER driver);
MSSAPI void __stdcall AIL_set_digital_master_volume(HDIGDRIVER driver, int volume);
MSSAPI int __stdcall AIL_enumerate_3D_providers(HPROENUM* next, HPROVIDER* provider, char** name);
MSSAPI int __stdcall AIL_open_3D_provider(HPROVIDER provider);
MSSAPI void __stdcall AIL_close_3D_provider(HPROVIDER provider);
MSSAPI void __stdcall AIL_set_3D_speaker_type(HPROVIDER provider, int type);
MSSAPI HSAMPLE __stdcall AIL_allocate_sample_handle(HDIGDRIVER driver);
MSSAPI void __stdcall AIL_release_sample_handle(HSAMPLE sample);
MSSAPI void __stdcall AIL_init_sample(HSAMPLE sample);
MSSAPI void __stdcall AIL_stop_sample(HSAMPLE sample);
MSSAPI void __stdcall AIL_start_sample(HSAMPLE sample);
MSSAPI int __stdcall AIL_sample_status(HSAMPLE sample);
MSSAPI int __stdcall AIL_set_sample_file(HSAMPLE sample, const void* data, int block);
MSSAPI void __stdcall AIL_set_sample_playback_rate(HSAMPLE sample, int rate);
MSSAPI void __stdcall AIL_set_sample_volume(HSAMPLE sample, int volume);
MSSAPI void __stdcall AIL_set_sample_pan(HSAMPLE sample, int pan);
MSSAPI void __stdcall AIL_set_sample_loop_count(HSAMPLE sample, int count);
MSSAPI void __stdcall AIL_set_sample_loop_block(HSAMPLE sample, int start, int end);
MSSAPI H3DSAMPLE __stdcall AIL_allocate_3D_sample_handle(HPROVIDER provider);
MSSAPI void __stdcall AIL_release_3D_sample_handle(H3DSAMPLE sample);
MSSAPI void __stdcall AIL_stop_3D_sample(H3DSAMPLE sample);
MSSAPI void __stdcall AIL_start_3D_sample(H3DSAMPLE sample);
MSSAPI int __stdcall AIL_set_3D_sample_file(H3DSAMPLE sample, const void* data);
MSSAPI void __stdcall AIL_set_3D_sample_playback_rate(H3DSAMPLE sample, int rate);
MSSAPI void __stdcall AIL_set_3D_sample_volume(H3DSAMPLE sample, int volume);
MSSAPI void __stdcall AIL_set_3D_sample_loop_count(H3DSAMPLE sample, int count);
MSSAPI void __stdcall AIL_set_3D_sample_loop_block(H3DSAMPLE sample, int start, int end);
MSSAPI void __stdcall AIL_set_3D_sample_distances(H3DSAMPLE sample, float maxDistance, float minDistance);
MSSAPI void __stdcall AIL_set_3D_position(H3DSAMPLE object, float x, float y, float z);
MSSAPI void __stdcall AIL_set_3D_velocity_vector(H3DSAMPLE object, float dx, float dy, float dz);
MSSAPI void __stdcall AIL_update_3D_position(H3DSAMPLE object, float dt);
MSSAPI AILSAMPLECB __stdcall AIL_register_EOS_callback(HSAMPLE sample, AILSAMPLECB callback);
MSSAPI AIL3DSAMPLECB __stdcall AIL_register_3D_EOS_callback(H3DSAMPLE sample, AIL3DSAMPLECB callback);
MSSAPI void __stdcall AIL_mem_free_lock(void* ptr);
MSSAPI int __stdcall AIL_file_type(const void* data, unsigned long size);
MSSAPI int __stdcall AIL_WAV_info(const void* data, AILSOUNDINFO* info);
MSSAPI int __stdcall AIL_decompress_ADPCM(const AILSOUNDINFO* info, void** out, unsigned long* outSize);
MSSAPI int __stdcall AIL_decompress_ASI(const void* data, unsigned long size, const char* name, void** out,
                                        unsigned long* outSize, void* callback);
MSSAPI HSTREAM __stdcall AIL_open_stream(HDIGDRIVER driver, const char* name, int memory);
MSSAPI void __stdcall AIL_close_stream(HSTREAM stream);
MSSAPI void __stdcall AIL_start_stream(HSTREAM stream);
MSSAPI void __stdcall AIL_set_stream_volume(HSTREAM stream, int volume);
MSSAPI void __stdcall AIL_set_stream_loop_count(HSTREAM stream, int count);
#undef MSSAPI

/* RAD Bink (binkw32.dll): routes Bink audio through the Miles driver. */
extern "C" __declspec(dllimport) void* __stdcall BinkOpenMiles(unsigned long param);
extern "C" __declspec(dllimport) int __stdcall BinkSetSoundSystem(void* open, unsigned long param);
#endif
