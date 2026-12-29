#include "../common.h"
#include "SDL_screen.h"

#ifdef SDL_OPENGL_BLIT
  #include "SDL_opengl.h"
#endif

SDL_Surface *screen = NULL;
SDL_Surface *real_screen = NULL;
SDL_Surface *menu_screen = NULL;
u32 last_scale_factor; /* legacy scale_factor, retained disabled */
#ifdef IPU_SCALING
static int last_ipu_mode = -1;
static void apply_ipu_mode(void)
{
  /* 0=stretch, 1=aspect, 2=integer, 3=Sharp Stretch (env 0) */
  const char *mode = (config.ipu_mode == 0 || config.ipu_mode == 3) ?
                     "0" : (config.ipu_mode == 2) ? "2" : "1";
  setenv("SDL_VIDEO_KMSDRM_SCALING_MODE", mode, 1);
}
#endif
u8 *real_screen_pixels;

#ifdef IPU_SCALING
/* Prescale (RG350 fork, 2026-12-29): on a 640x480 panel only, some
   game surfaces are rendered into a cached intermediate buffer and
   integer-prescaled into the SDL surface in update_screen(), so the
   JZ4770 IPU only does the final fractional step:
   - Aspect (ipu_mode 1): every 512-wide height (192/224/240) is
     line-doubled (512x384/448/480) and presented in a 640-wide
     surface centred at x=64.  A native 512xY aspect picture is the
     wrong ratio (512 PCE pixels are about half width), and the
     padded letterbox also avoids the OpenDingux KMSDRM aspect
     scaler mis-centring a pillarbox surface (x offset about
     double, right side cropped; integer is correct on hardware).
   - Sharp Stretch (ipu_mode 3, env stretch): 256/352 widths are
     doubled in both axes (512/704 x 2Y), 512 width only in height
     (512 x 2Y), then the IPU stretches to fill the panel.  The
     704-wide surface is wider than the panel; whether KMSDRM
     downscales it whole or crops is not yet hardware-verified.
   - Stretch (0) and Integer (2) keep native surfaces, and a
     320x240 panel always keeps native surfaces (no conversion
     step on the small panel).
   The intermediate has guard rows past the logical height because
   status/input messages are drawn at y=218..237 regardless of
   surface height; only the logical rows are prescaled. */
#define PRESCALE_MAX_WIDTH 512
#define PRESCALE_GUARD_ROWS 256
#define PRESCALE_PAD_WIDTH 640
#define PRESCALE_PAD_X 64
static u16 *prescale_buffer = NULL;
static int prescale_active = 0;
static int prescale_padded = 0;
static int prescale_x2 = 0;
static u32 prescale_src_width = 0;
static u32 prescale_src_height = 0;

/* Panel detection: the prescale decision is geometric, so detect a
   640x480 panel, not the RG350M model name (some RG350P units have
   the high-resolution panel).  Read once, before the first
   SDL_SetVideoMode, and cache: SDL_ListModes containing 640x480 OR
   /sys/class/graphics/fb0/virtual_size == 640,480 (the pair the
   universal SimpleMenu build uses).  Raw inputs are kept for the
   DEBUG scaling log. */
static int panel_640x480 = -1;
static int panel_listmodes_640 = 0;
static int panel_vsize_w = 0;
static int panel_vsize_h = 0;
static int panel_current_w = 0;
static int panel_current_h = 0;

static int detect_panel_640x480(void)
{
  SDL_Rect **modes;
  const SDL_VideoInfo *info;
  FILE *fp;
  int i;

  if(panel_640x480 >= 0)
    return panel_640x480;

  modes = SDL_ListModes(NULL, SDL_NOFRAME | SDL_SWSURFACE);
  if(modes != NULL && modes != (SDL_Rect **)-1)
  {
    for(i = 0; modes[i] != NULL; i++)
    {
      if(modes[i]->w == 640 && modes[i]->h == 480)
        panel_listmodes_640 = 1;
    }
  }

  fp = fopen("/sys/class/graphics/fb0/virtual_size", "r");
  if(fp != NULL)
  {
    if(fscanf(fp, "%d,%d", &panel_vsize_w, &panel_vsize_h) != 2)
    {
      panel_vsize_w = 0;
      panel_vsize_h = 0;
    }
    fclose(fp);
  }

  info = SDL_GetVideoInfo();
  if(info != NULL)
  {
    panel_current_w = info->current_w;
    panel_current_h = info->current_h;
  }

  panel_640x480 = panel_listmodes_640 ||
   (panel_vsize_w == 640 && panel_vsize_h == 480);
  return panel_640x480;
}

static int want_prescale(u32 width, u32 height, u32 game,
 int *padded, int *x2)
{
  *padded = 0;
  *x2 = 0;

  if(game != 1 || !detect_panel_640x480())
    return 0;
  if(height != 192 && height != 224 && height != 240)
    return 0;

  if(config.ipu_mode == 1 && width == 512)
  {
    *padded = 1;
    return 1;
  }
  if(config.ipu_mode == 3 &&
   (width == 256 || width == 352 || width == 512))
  {
    *x2 = (width != 512);
    return 1;
  }
  return 0;
}
#endif

#ifdef IPU_SCALING
u32 game_width = 0, game_height = 0;
#endif

#ifdef SDL_OPENGL_BLIT

GLuint pixel_buffer_objects[2];
GLuint texture_handle;
GLubyte pbo_buffer[320 * 240 * 2];
GLubyte *pbo_pixels;
u32 pbo_index = 0;
u32 pbo_next_index = 1;

void bind_texture(void)
{
  glBindTexture(GL_TEXTURE_2D, texture_handle);
  glBindBufferARB(GL_PIXEL_UNPACK_BUFFER_ARB, pixel_buffer_objects[pbo_index]);
  glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 320, 240, GL_RGBA,
   GL_UNSIGNED_SHORT_1_5_5_5_REV, 0);

  glBindBufferARB(GL_PIXEL_UNPACK_BUFFER_ARB,
    pixel_buffer_objects[pbo_next_index]);
  glBufferDataARB(GL_PIXEL_UNPACK_BUFFER_ARB, 320 * 240 * 2, 0,
   GL_STREAM_DRAW_ARB);
  pbo_pixels =
   (GLubyte*)glMapBufferARB(GL_PIXEL_UNPACK_BUFFER_ARB, GL_WRITE_ONLY_ARB);
}

#endif

void update_screen()
{
#ifdef SDL_OPENGL_BLIT
  if(config.use_opengl)
  {
    glUnmapBufferARB(GL_PIXEL_UNPACK_BUFFER_ARB);
    glBindBufferARB(GL_PIXEL_UNPACK_BUFFER_ARB, 0);

    glBindTexture(GL_TEXTURE_2D, texture_handle);

    glBegin(GL_QUADS);
    glTexCoord2f(0, 0);
    glVertex3f(0, 0, 0);
    glTexCoord2f(1, 0);
    glVertex3f(1, 0, 0);
    glTexCoord2f(1, 1);
    glVertex3f(1, 1, 0);
    glTexCoord2f(0, 1);
    glVertex3f(0, 1, 0);
    glEnd();

    glBindTexture(GL_TEXTURE_2D, 0);

    SDL_GL_SwapBuffers();

    pbo_index = (pbo_index + 1) % 2;
    pbo_next_index = (pbo_next_index + 1) % 2;

    bind_texture();
  }
  else
#endif
  {
#ifdef IPU_SCALING
	if(prescale_active && screen != NULL && prescale_buffer != NULL)
	{
		u32 i, x;
		u16 *src = prescale_buffer;
		u8 *dest = (u8 *)screen->pixels;
		u32 dest_width = prescale_x2 ? prescale_src_width * 2 :
		 prescale_src_width;
		for(i = 0; i < prescale_src_height; i++)
		{
			if(prescale_padded)
			{
				memset(dest, 0, screen->pitch);
				memset(dest + screen->pitch, 0, screen->pitch);
				memcpy(dest + PRESCALE_PAD_X * 2, src,
				 prescale_src_width * 2);
				memcpy(dest + screen->pitch + PRESCALE_PAD_X * 2,
				 src, prescale_src_width * 2);
			}
			else if(prescale_x2)
			{
				u16 *row = (u16 *)dest;
				for(x = 0; x < prescale_src_width; x++)
				{
					row[x * 2] = src[x];
					row[x * 2 + 1] = src[x];
				}
				memcpy(dest + screen->pitch, dest,
				 dest_width * 2);
			}
			else
			{
				memcpy(dest, src, prescale_src_width * 2);
				memcpy(dest + screen->pitch, src,
				 prescale_src_width * 2);
			}
			src += prescale_src_width;
			dest += screen->pitch * 2;
		}
	}
#endif
	SDL_Flip(screen);
  }
}

void set_screen_resolution(u32 width, u32 height, u32 game)
{
#ifdef IPU_SCALING
	apply_ipu_mode();
	{
		int want_padded = 0;
		int want_x2 = 0;
		int want_pre = want_prescale(width, height, game,
		 &want_padded, &want_x2);
		u32 surface_width = want_padded ? PRESCALE_PAD_WIDTH :
		 (want_pre && want_x2) ? width * 2 : width;
		u32 surface_height = want_pre ? height * 2 : height;
		if (screen != NULL && surface_width == (u32)screen->w &&
		    surface_height == (u32)screen->h &&
		    prescale_active == want_pre &&
		    prescale_padded == want_padded &&
		    prescale_x2 == want_x2 &&
		    prescale_src_width == (want_pre ? width : 0) &&
		    prescale_src_height == (want_pre ? height : 0) &&
		    last_ipu_mode == (int)config.ipu_mode)
		{
			if (game == 1)
			{
				game_width = width;
				game_height = height;
			}
			return;
		}
		prescale_active = want_pre;
		prescale_padded = want_padded;
		prescale_x2 = want_x2;
		prescale_src_width = want_pre ? width : 0;
		prescale_src_height = want_pre ? height : 0;
		if (want_pre && prescale_buffer == NULL)
		{
			prescale_buffer = calloc(PRESCALE_MAX_WIDTH *
			 PRESCALE_GUARD_ROWS, sizeof(u16));
			if (prescale_buffer == NULL)
			{
				prescale_active = 0;
				prescale_padded = 0;
				prescale_x2 = 0;
				prescale_src_width = 0;
				prescale_src_height = 0;
				surface_width = width;
				surface_height = height;
			}
		}
		width = surface_width;
		height = surface_height;
	}
	if (game == 1)
	{
		game_width = prescale_active ? prescale_src_width : width;
		game_height = prescale_active ? prescale_src_height : height;
		for(uint32_t i = 0; i < 242; i++)
		{
			vce.pixels_drawn[i] = game_width;
		}
	}
#endif
	
#ifdef SDL_OPENGL_BLIT
  if(config.use_opengl)
  {
    screen = SDL_SetVideoMode(width, height, 16, SDL_OPENGL);

    glShadeModel(GL_FLAT);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4); 

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);

    glDisable(GL_COLOR_MATERIAL);

    glClearColor(0, 0, 0, 0);

    glGenTextures(1, &texture_handle);
    glBindTexture(GL_TEXTURE_2D, texture_handle);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 320, 240, 0,
     GL_RGBA, GL_UNSIGNED_SHORT_1_5_5_5_REV, (GLvoid *)pbo_buffer);
    glBindTexture(GL_TEXTURE_2D, 0);

    glGenBuffers(2, pixel_buffer_objects);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER_ARB, pixel_buffer_objects[0]);
    glBufferData(GL_PIXEL_UNPACK_BUFFER_ARB, 320 * 240 * 2, 0, GL_STREAM_DRAW);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER_ARB, pixel_buffer_objects[1]);
    glBufferData(GL_PIXEL_UNPACK_BUFFER_ARB, 320 * 240 * 2, 0, GL_STREAM_DRAW);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER_ARB, 0);

    glOrtho(0, 1, 0, 1, -1, 1);
    bind_texture();
  }
  else
#endif
  {
    u16 *old_pixels = NULL;
    
#ifdef IPU_SCALING
    if (menu_screen == NULL)
    {
		menu_screen = SDL_CreateRGBSurface(SDL_SWSURFACE, 320, 240, 16, 0,0,0,0);
	}
#endif

    if(screen != NULL)
    {
#ifdef IPU_SCALING
		SDL_SoftStretch(screen, NULL, menu_screen, NULL);
#else
	  old_pixels = malloc((width * height) * 2);
      copy_screen(old_pixels, width, height);
#endif
      SDL_FreeSurface(screen);
    }

#ifndef IPU_SCALING
	screen = SDL_SetVideoMode(RESOLUTION_WIDTH, RESOLUTION_HEIGHT, 16, SDL_HWSURFACE);
#else
	screen = SDL_SetVideoMode(width, height, 16, SDL_HWSURFACE
#ifdef SDL_TRIPLEBUF
	| SDL_TRIPLEBUF
#endif
	);
#endif	
	if (screen == NULL)
	{
		printf("SDL_Init failed: %s\n", SDL_GetError());
	}

#ifdef IPU_SCALING
	if (menu_screen != NULL && screen != NULL) SDL_SoftStretch(menu_screen, NULL, screen, NULL);
	real_screen_pixels = screen->pixels;
#else
	real_screen_pixels = screen->pixels;
	if(old_pixels != NULL)
	{
		blit_screen(old_pixels);
		free(old_pixels);
	}
#endif
#ifdef IPU_SCALING
    last_ipu_mode = (int)config.ipu_mode;
#endif
    last_scale_factor = config.scale_factor;
  }

  //SDL_WM_SetCaption("Temper PC-Engine Emulator", "Temper");
}

void *get_screen_ptr()
{
#ifdef SDL_OPENGL_BLIT
  if(config.use_opengl)
    return pbo_pixels;
#endif

#ifdef IPU_SCALING
  if(prescale_active && prescale_buffer != NULL)
    return prescale_buffer;
#endif
  return screen->pixels;
}

u32 get_screen_pitch()
{
  if(config.use_opengl)
    return 320;

#ifdef IPU_SCALING
  if(prescale_active)
    return prescale_src_width;
#endif
  return (screen->w);
}

void clear_screen()
{
  u32 i;
  u32 pitch = get_screen_pitch();
  u16 *pixels = get_screen_ptr();

#ifdef IPU_SCALING
  for(i = 0; i < (u32)Get_Video_Height(); i++)
#else
  for(i = 0; i < (u32)screen->h; i++)
#endif
  {
    memset(pixels, 0, pitch * 2);
    pixels += pitch;
  }
}

void clear_line_edges(u32 line_number, u32 color, u32 edge, u32 middle)
{
  u32 *dest = (u32 *)((u16 *)get_screen_ptr() +
   (line_number * get_screen_pitch()));
  u32 i;

  color |= (color << 16);

  edge /= 2;
  middle /= 2;

  for(i = 0; i < edge; i++)
  {
    *dest = color;
    dest++;
  }

  dest += middle;

  for(i = 0; i < edge; i++)
  {
    *dest = color;
    dest++;
  }
}

void set_single_buffer_mode()
{
}

void set_multi_buffer_mode()
{
}

void clear_all_buffers()
{
}

void Kill_video()
{
	/*if (screen != NULL)
	{
		SDL_FreeSurface(screen);
	}*/
	
	if (real_screen != NULL)
	{
		SDL_FreeSurface(real_screen);
		real_screen = 0;
	}
	
	#ifdef IPU_SCALING
	if (menu_screen != NULL)
	{
		SDL_FreeSurface(menu_screen);
		menu_screen = 0;
	}
	#endif
}

#ifdef IPU_SCALING
int Get_Video_Height()
{
	/* Logical game height: prescaled SDL surfaces are twice the
	   logical height, but the renderer must still stop at the
	   logical line count. */
	if(prescale_active)
		return prescale_src_height;
	return screen->h;
}
#endif
