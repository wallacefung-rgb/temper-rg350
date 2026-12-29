#include "../common.h"
#include "SDL_screen.h"

static void msleep(unsigned char milisec)
{
	struct timespec req={0};
	time_t sec=(unsigned short)(milisec/1000);

	milisec=milisec-(sec*1000);
	req.tv_sec=sec;
	req.tv_nsec=milisec*1000000L;

	while(nanosleep(&req,&req)==-1)
	continue;
}

void get_ticks_us(u64 *ticks_return)
{
	*ticks_return = (SDL_GetTicks() * 1000);
}

void delay_us(u32 delay)
{

	/*or*/
	msleep(delay / 1000);
}

config_struct config =
{
  // u32 pad[16];
  {
    CONFIG_BUTTON_UP, CONFIG_BUTTON_DOWN, CONFIG_BUTTON_LEFT,
    CONFIG_BUTTON_RIGHT, CONFIG_BUTTON_I, CONFIG_BUTTON_II,
    CONFIG_BUTTON_III, CONFIG_BUTTON_IV, CONFIG_BUTTON_V,
    CONFIG_BUTTON_VI, CONFIG_BUTTON_RUN, CONFIG_BUTTON_SELECT,
    CONFIG_BUTTON_NONE, CONFIG_BUTTON_NONE, CONFIG_BUTTON_NONE,
    CONFIG_BUTTON_NONE
  },
  0,                 // u32 show_fps;
  1,                 // u32 enable_sound;
  0,                 // u32 fast_forward;
  44100,             // u32 audio_output_frequency;
  1,                 // u32 patch_idle_loops;
  SS_SNAPSHOT_FULL,   // u32 snapshot_format;
  0,                 // u32 force_usa;

  300,               // u32 clock_speed; hurr mr pc is faster
  0,                 // u32 gp2x_ram_timings;
  100,               // u32 gp2x_gamma_percent;
  0,                 // u32 six_button_pad;
  CD_SYSTEM_TYPE_V3, // cd_system_type_enum cd_system_type;
  1,                 // u32 bz2_savestates;
  0,                 // u32 per_game_bram;
  0,                 // u32 sound_double;
  SCALE_1x,          // u32 scale_factor;
  0,                 // u32 fast_cd_access;
  0,                 // u32 fast_cd_load;
  0,                 // u32 scale_width;
  0,                 // u32 unlimit_sprites
  0,                 // u32 compatibility_mode

  "Temper User",     // char netplay_username[16];
  NETPLAY_TYPE_NONE, // u32 netplay_type;
  12345,             // u32 netplay_port;
  0x7F000001,        // u32 netplay_ip;
  3,                 // u32 netplay_server_frame_latency;
  1,                 // u32 ipu_mode; default aspect fit
  0,                 // u32 ipu_512_double; retained disabled
};

void synchronize()
{
  static u64 last_ticks = 0;

  if(last_ticks != 0)
  {
    u64 current_ticks;
    s32 delay;

    // Point B, the beginning of the new frame.
    get_ticks_us(&current_ticks);

    delay = (15000 - (current_ticks - last_ticks));

    if((delay > 0) && (config.fast_forward == 0))
      delay_us(delay);
  }

  get_ticks_us(&last_ticks);
}

static char *saved_ipu_scaling_mode = NULL;
static int saved_ipu_scaling_mode_set = 0;

void platform_initialize()
{
#ifdef IPU_SCALING
  const char *old_mode = getenv("SDL_VIDEO_KMSDRM_SCALING_MODE");
  saved_ipu_scaling_mode_set = (old_mode != NULL);
  saved_ipu_scaling_mode = old_mode ? strdup(old_mode) : NULL;
  /* Default aspect fit before SDL_Init; config is loaded later and
     set_screen_resolution() reapplies the saved choice. */
  setenv("SDL_VIDEO_KMSDRM_SCALING_MODE", "1", 1);
#endif
  SDL_Init(SDL_INIT);
  SDL_ShowCursor(0);
}

void platform_quit()
{
#ifndef PANDORA_BUILD
  show_profile_stats();
#endif
  SDL_Quit();
#ifdef IPU_SCALING
  if(saved_ipu_scaling_mode_set && saved_ipu_scaling_mode)
    setenv("SDL_VIDEO_KMSDRM_SCALING_MODE", saved_ipu_scaling_mode, 1);
  else
    unsetenv("SDL_VIDEO_KMSDRM_SCALING_MODE");
  free(saved_ipu_scaling_mode);
  saved_ipu_scaling_mode = NULL;
#endif
}

void set_gamma(u32 gamma)
{
	int error;
	float gam = gamma;
	gam = gam / 100;
	error = SDL_SetGamma(gam, gam, gam);
}

