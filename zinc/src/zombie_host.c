/*
 * Zombie Attack: the SF3500/H.OS host for the Zinc rewrite.
 *
 * Part of a modified version of Zombie Attack by Kamil Pawlowski (2009).
 * Copyright (C) 2026 AthruZ (Kryptikone316)
 * SPDX-License-Identifier: GPL-3.0-or-later
 * No warranty. See LICENSE and NOTICE.md.
 *
 * Only what Zinc cannot do for itself is here: loading the art and sounds,
 * the screen and the pixel operations on it (fill, copy part of a sheet, with
 * a flip or a tint, or as one colour), the layer under the sprites, the sound
 * mixer, the gamepad, the clock, and reading and writing a named file. The
 * game, what to draw, and what the saved settings and scores say are in
 * zombie_game.zc, zombie_draw.zc and zombie_store.zc.
 */
#define _GNU_SOURCE

#include "hwdisp.h"
#include "hwaudio.h"
#include "joykey.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define GAME_W 640
#define GAME_H 480
#define ASSET_COUNT 40
#define WAVE_COUNT 13
#define WAVE_CHANNELS 4
/* The original samples are 8-bit; this leaves headroom when four overlap. */
#define WAVE_GAIN 96
/* About 60 ms queued ahead of the audio thread. */
#define AUDIO_TARGET_FRAMES 2880
#define AUDIO_MAX_FRAMES 4800
#define ASSET_FARM 0
#define ASSET_COMMANDO 1
#define ASSET_ZOMBIE 2
#define ASSET_BULLET 3
#define ASSET_PICKUP_HEALTH 4
#define ASSET_PICKUP_DAMAGE 5
#define ASSET_STATUS_DAMAGE 6
#define ASSET_STATUS_POISON 7
#define ASSET_STATUS_CRIPPLE 8
#define ASSET_ANIMAL_CHICKEN 9
#define ASSET_ANIMAL_PIG 10
#define ASSET_ANIMAL_SHEEP 11
#define ASSET_ANIMAL_GOAT 12
#define ASSET_ANIMAL_COW 13
#define ASSET_ANIMAL_LLAMA 14
#define ASSET_ANIMAL_UNICORN 15
#define ASSET_PICKUP_SPEED 16
#define ASSET_PICKUP_RAPID 17
#define ASSET_STATUS_SPEED 18
#define ASSET_STATUS_RAPID 19
#define ASSET_COW_PIE 20
#define ASSET_ANIMAL_CROW 21
#define ASSET_RESCUE_PIG 22
#define ASSET_WOLF 23
#define ASSET_DOG 24
#define ASSET_PICKUP_AMMO 25
#define ASSET_MOWER 26
#define ASSET_CHIPPER 27
#define ASSET_SQUIRREL 28
#define ASSET_BAD_NUT 29
#define ASSET_ICON 30
#define ASSET_YETI 31
#define ASSET_FARMER 32
/* The original sky layers serve both modes. The font is Classic only. */
#define ASSET_SKY 33
#define ASSET_SUNMOON 34
#define ASSET_FONT 35
/* Enhanced only. */
#define ASSET_COYOTE 36
#define ASSET_RABBIT 37
#define ASSET_CORPSES 38
#define ASSET_YETI_ALLY 39

typedef struct {
    int w;
    int h;
    unsigned short *pixels;
} image_t;

static unsigned short framebuffer[GAME_W * GAME_H];
static image_t assets[ASSET_COUNT];
static int display_active;
static int audio_active;
static char data_root[512];
static char asset_root[512];
static int sound_volume = 5;
static int music_volume = 5;
static int global_volume = 5;
static const unsigned short transparent = 0xf81f;

static const char *asset_names[ASSET_COUNT] = {
    "farm.bmp", "commando.bmp", "zombie.bmp", "bullet.bmp",
    "pickup-health.bmp", "pickup-damage.bmp", "status-damage.bmp",
    "status-poison.bmp", "status-cripple.bmp", "animal-chicken.bmp",
    "animal-pig.bmp", "animal-sheep.bmp", "animal-goat.bmp",
    "animal-cow.bmp", "animal-llama.bmp", "animal-unicorn.bmp",
    "pickup-speed.bmp", "pickup-rapid.bmp", "status-speed.bmp",
    "status-rapid.bmp", "cow-pie.bmp", "animal-crow.bmp",
    "rescue-piglet.bmp", "big-bad-wolf.bmp", "beagle-buddy.bmp",
    "pickup-ammo.bmp", "lawn-mower.bmp", "wood-chipper.bmp",
    "squirrel.bmp", "bad-nut.bmp", "icon.bmp", "yeti.bmp",
    "farmer-easter-egg.bmp", "sky.bmp", "sunmoon.bmp", "font.bmp",
    "zombie-coyote.bmp", "zombie-rabbit.bmp", "corpses.bmp", "yeti-ally.bmp"
};

typedef struct {
    unsigned char *samples;   /* unsigned 8-bit mono */
    unsigned int length;
    unsigned int rate;
} wave_t;

typedef struct {
    const wave_t *wave;
    unsigned int position;
    unsigned int fraction;    /* in 1/HWAUDIO_RATE of a source sample */
} wave_channel_t;

static const char *wave_names[WAVE_COUNT] = {
    "gun.wav", "zombie_hit.wav",
    "zombie_sound01.wav", "zombie_sound02.wav", "zombie_sound03.wav",
    "zombie_sound04.wav", "zombie_sound05.wav", "zombie_sound06.wav",
    "zombie_sound07.wav", "zombie_sound08.wav",
    "surround01.wav", "surround02.wav", "surround03.wav"
};
static wave_t waves[WAVE_COUNT];
static wave_channel_t wave_channels[WAVE_CHANNELS];
/* The farm layer, drawn over the sky. Classic stamps fallen zombies onto it. */
static unsigned short layer[GAME_W * GAME_H];
/* Rows with nothing see-through. Stamps only add solid pixels. */
static unsigned char layer_row_solid[GAME_H];

static unsigned short rd16(const unsigned char *p)
{
    return (unsigned short)(p[0] | ((unsigned short)p[1] << 8));
}

static unsigned int rd32(const unsigned char *p)
{
    return (unsigned int)p[0] |
           ((unsigned int)p[1] << 8) |
           ((unsigned int)p[2] << 16) |
           ((unsigned int)p[3] << 24);
}

static unsigned short rgb565(unsigned char r, unsigned char g, unsigned char b)
{
    return (unsigned short)(((unsigned short)(r >> 3) << 11) |
                            ((unsigned short)(g >> 2) << 5) |
                            (unsigned short)(b >> 3));
}

static int load_bmp(const char *path, image_t *image)
{
    FILE *file;
    unsigned char *data;
    long length;
    unsigned int pixels_offset, dib_size, colors_used;
    int width, height, top_down, bpp, x, y;
    unsigned int row_bytes;

    memset(image, 0, sizeof(*image));
    file = fopen(path, "rb");
    if (!file) return -1;
    if (fseek(file, 0, SEEK_END) != 0) { fclose(file); return -1; }
    length = ftell(file);
    if (length < 64 || fseek(file, 0, SEEK_SET) != 0) { fclose(file); return -1; }
    data = (unsigned char *)malloc((size_t)length);
    if (!data) { fclose(file); return -1; }
    if (fread(data, 1, (size_t)length, file) != (size_t)length) {
        free(data); fclose(file); return -1;
    }
    fclose(file);

    if (data[0] != 'B' || data[1] != 'M') { free(data); return -1; }
    pixels_offset = rd32(data + 10);
    dib_size = rd32(data + 14);
    if (dib_size < 40 || 14 + dib_size > (unsigned int)length) { free(data); return -1; }
    width = (int)rd32(data + 18);
    height = (int)rd32(data + 22);
    bpp = (int)rd16(data + 28);
    colors_used = rd32(data + 46);
    top_down = height < 0;
    if (height < 0) height = -height;
    if (width <= 0 || height <= 0 || (bpp != 1 && bpp != 4 && bpp != 8) ||
        rd32(data + 30) != 0 || pixels_offset >= (unsigned int)length) {
        free(data); return -1;
    }

    image->pixels = (unsigned short *)malloc((size_t)width * (size_t)height * sizeof(unsigned short));
    if (!image->pixels) { free(data); return -1; }
    image->w = width;
    image->h = height;
    if (!colors_used) colors_used = 1u << bpp;
    row_bytes = ((unsigned int)width * (unsigned int)bpp + 31u) / 32u * 4u;

    for (y = 0; y < height; y++) {
        int source_y = top_down ? y : height - 1 - y;
        const unsigned char *row = data + pixels_offset + (size_t)source_y * row_bytes;
        for (x = 0; x < width; x++) {
            unsigned int index;
            unsigned int palette_offset;
            unsigned char b, g, r;
            if (bpp == 8) index = row[x];
            else if (bpp == 4) index = (row[x / 2] >> ((x & 1) ? 0 : 4)) & 15u;
            else index = (row[x / 8] >> (7 - (x & 7))) & 1u;
            if (index >= colors_used) index = 0;
            palette_offset = 14u + dib_size + index * 4u;
            if (palette_offset + 2u >= (unsigned int)length) {
                b = g = r = 0;
            } else {
                b = data[palette_offset];
                g = data[palette_offset + 1];
                r = data[palette_offset + 2];
            }
            image->pixels[y * width + x] = rgb565(r, g, b);
        }
    }
    free(data);
    return 0;
}

static void release_assets(void)
{
    int i;
    for (i = 0; i < ASSET_COUNT; i++) {
        free(assets[i].pixels);
        assets[i].pixels = NULL;
    }
}

/* Classic is the original game's own sheets and nothing else. */
static int classic_asset(int index)
{
    return index == ASSET_FARM || index == ASSET_COMMANDO ||
           index == ASSET_ZOMBIE || index == ASSET_BULLET ||
           index == ASSET_SKY || index == ASSET_SUNMOON ||
           index == ASSET_FONT;
}

static int load_asset_set(const char *directory, int classic)
{
    char path[512];
    int i;

    release_assets();
    for (i = 0; i < ASSET_COUNT; i++) {
        if (classic ? !classic_asset(i) : i == ASSET_FONT) continue;
        snprintf(path, sizeof(path), "%s/%s", directory, asset_names[i]);
        if (load_bmp(path, &assets[i]) != 0) {
            fprintf(stderr, "zombie: unable to load %s\n", path);
            release_assets();
            return -1;
        }
    }
    snprintf(asset_root, sizeof(asset_root), "%s", directory);
    return 0;
}

static unsigned int rd_tag(const unsigned char *p, const char *tag)
{
    return memcmp(p, tag, 4) == 0;
}

/* Accepts what the original ships: uncompressed 8-bit mono PCM. */
static int load_wav(const char *path, wave_t *wave)
{
    FILE *file;
    unsigned char header[12], chunk[8], format[16];
    unsigned int size;
    unsigned int rate = 0;

    file = fopen(path, "rb");
    if (!file) return -1;
    if (fread(header, 1, 12, file) != 12 || !rd_tag(header, "RIFF") ||
        !rd_tag(header + 8, "WAVE")) {
        fclose(file);
        return -1;
    }
    while (fread(chunk, 1, 8, file) == 8) {
        size = rd32(chunk + 4);
        if (size > 4u * 1024u * 1024u) break;
        if (rd_tag(chunk, "fmt ") && size >= 16) {
            if (fread(format, 1, 16, file) != 16) break;
            if (rd16(format) != 1 || rd16(format + 2) != 1 ||
                rd16(format + 14) != 8) break;
            rate = rd32(format + 4);
            if (fseek(file, (long)(size - 16 + (size & 1)), SEEK_CUR) != 0)
                break;
        } else if (rd_tag(chunk, "data") && rate > 0 && size > 0) {
            wave->samples = (unsigned char *)malloc(size);
            if (!wave->samples) break;
            wave->length = (unsigned int)fread(wave->samples, 1, size, file);
            wave->rate = rate;
            fclose(file);
            return 0;
        } else if (fseek(file, (long)(size + (size & 1)), SEEK_CUR) != 0) {
            break;
        }
    }
    fclose(file);
    return -1;
}

/* The port ships its own sounds in classic/. A player's copies of the original
   samples, which the package cannot include, take precedence file by file from
   original-sounds/. See README.md. */
static void load_waves(void)
{
    char path[512];
    int i, originals = 0, replacements = 0;
    for (i = 0; i < WAVE_COUNT; i++) {
        snprintf(path, sizeof(path), "%s/original-sounds/%s", data_root,
                 wave_names[i]);
        if (load_wav(path, &waves[i]) == 0) {
            originals++;
            continue;
        }
        if (access(path, F_OK) == 0)
            fprintf(stderr, "zombie: %s is not an 8-bit mono PCM WAV; "
                    "using the port's sound\n", path);
        snprintf(path, sizeof(path), "%s/classic/%s", data_root, wave_names[i]);
        if (load_wav(path, &waves[i]) == 0)
            replacements++;
        else
            fprintf(stderr, "zombie: unable to load %s\n", path);
    }
    fprintf(stderr, "zombie: classic sounds: %d original, %d from the port\n",
            originals, replacements);
}

static void release_waves(void)
{
    int i;
    memset(wave_channels, 0, sizeof(wave_channels));
    for (i = 0; i < WAVE_COUNT; i++) {
        free(waves[i].samples);
        waves[i].samples = NULL;
    }
}

void zombie_host_wave_play(int channel, int wave)
{
    if (channel < 0 || channel >= WAVE_CHANNELS ||
        wave < 0 || wave >= WAVE_COUNT || !waves[wave].samples) return;
    wave_channels[channel].wave = &waves[wave];
    wave_channels[channel].position = 0;
    wave_channels[channel].fraction = 0;
}

void zombie_host_wave_stop(int channel)
{
    if (channel >= 0 && channel < WAVE_CHANNELS)
        wave_channels[channel].wave = NULL;
}

int zombie_host_wave_playing(int channel)
{
    /* With no audio device nothing would ever finish; report busy. */
    if (!audio_active) return 1;
    if (channel < 0 || channel >= WAVE_CHANNELS) return 0;
    return wave_channels[channel].wave != NULL;
}

/* Next output sample of all playing channels, centred on zero. */
static int mix_waves(void)
{
    int i;
    int sum = 0;
    for (i = 0; i < WAVE_CHANNELS; i++) {
        wave_channel_t *channel = &wave_channels[i];
        const wave_t *wave = channel->wave;
        if (!wave) continue;
        sum += (int)wave->samples[channel->position] - 128;
        channel->fraction += wave->rate;
        while (channel->fraction >= HWAUDIO_RATE) {
            channel->fraction -= HWAUDIO_RATE;
            channel->position++;
        }
        if (channel->position >= wave->length) channel->wave = NULL;
    }
    if (sum > 127) sum = 127;
    if (sum < -127) sum = -127;
    return sum * WAVE_GAIN;
}

static unsigned short tint_pixel(unsigned short color, int tint)
{
    unsigned int r = (color >> 11) & 31u;
    unsigned int g = (color >> 5) & 63u;
    unsigned int b = color & 31u;
    if (tint == 1) {
        r = r + 8u > 31u ? 31u : r + 8u;
        g = g > 14u ? g - 14u : 0u;
        b = b > 8u ? b - 8u : 0u;
    } else if (tint == 2) {
        b = b + 10u > 31u ? 31u : b + 10u;
        r = r > 6u ? r - 6u : 0u;
        g = g > 8u ? g - 8u : 0u;
    } else if (tint == 3) {
        g = g + 12u > 63u ? 63u : g + 12u;
        r = r > 5u ? r - 5u : 0u;
        b = b > 5u ? b - 5u : 0u;
    }
    return (unsigned short)((r << 11) | (g << 5) | b);
}

static void blit_image(unsigned short *target, int asset, int sx, int sy,
                       int sw, int sh, int dx, int dy, int flip, int tint)
{
    image_t *image = &assets[asset];
    /* x and y count across the destination rectangle. */
    int x0 = 0, x1 = sw, y0 = 0, y1 = sh;
    int x, y, step;
    if (!image->pixels) return;

    /* Clip once, to both the screen and the source sheet, so the pixel loop
     * has no edge tests. */
    if (y0 < -dy) y0 = -dy;
    if (y0 < -sy) y0 = -sy;
    if (y1 > GAME_H - dy) y1 = GAME_H - dy;
    if (y1 > image->h - sy) y1 = image->h - sy;
    if (x0 < -dx) x0 = -dx;
    if (x1 > GAME_W - dx) x1 = GAME_W - dx;
    if (flip) {
        if (x0 < sx + sw - image->w) x0 = sx + sw - image->w;
        if (x1 > sx + sw) x1 = sx + sw;
    } else {
        if (x0 < -sx) x0 = -sx;
        if (x1 > image->w - sx) x1 = image->w - sx;
    }
    if (x0 >= x1) return;
    step = flip ? -1 : 1;

    for (y = y0; y < y1; y++) {
        const unsigned short *row = image->pixels + (sy + y) * image->w;
        unsigned short *to = target + (dy + y) * GAME_W + dx;
        int from = flip ? sx + sw - 1 - x0 : sx + x0;
        for (x = x0; x < x1; x++, from += step) {
            unsigned short color = row[from];
            if (color != transparent)
                to[x] = tint ? tint_pixel(color, tint) : color;
        }
    }
}

static void draw_image_tinted(int asset, int sx, int sy, int sw, int sh,
                              int dx, int dy, int flip, int tint)
{
    blit_image(framebuffer, asset, sx, sy, sw, sh, dx, dy, flip, tint);
}

static void draw_image(int asset, int sx, int sy, int sw, int sh,
                       int dx, int dy, int flip)
{
    draw_image_tinted(asset, sx, sy, sw, sh, dx, dy, flip, 0);
}

static void fill_rect(int x, int y, int w, int h, unsigned short color)
{
    int px, py;
    for (py = y; py < y + h; py++) {
        if (py < 0 || py >= GAME_H) continue;
        for (px = x; px < x + w; px++) {
            if (px >= 0 && px < GAME_W) framebuffer[py * GAME_W + px] = color;
        }
    }
}

static void audio_tone(int id);
void zombie_host_set_volumes(int sound, int music, int global);

int zombie_host_init(int unused)
{
    const char *data_dir = getenv("ZOMBIE_DATA");
    char path[512];
    (void)unused;

    if (!data_dir || !*data_dir) data_dir = "./data";
    snprintf(data_root, sizeof(data_root), "%s", data_dir);
    snprintf(path, sizeof(path), "%s/enhanced", data_dir);
    if (load_asset_set(path, 0) != 0 &&
        load_asset_set(data_dir, 0) != 0) {
        return -1;
    }
    load_waves();
    memset(framebuffer, 0, sizeof(framebuffer));
    joykey_init();
    display_active = hwdisp_init() == 0;
    if (display_active) {
        hwdisp_set_target_aspect(4, 3);
        /* The shared shim's nearest path is intentionally not used: its
         * staging buffer is reserved for a future scaler implementation. */
        hwdisp_set_filter(0);
    }
    audio_active = hwaudio_init() == 0;
    fprintf(stderr, "zombie: Zinc runtime display=%s audio=%s\n",
            display_active ? "active" : "unavailable",
            audio_active ? "active" : "unavailable");
    return 0;
}

int zombie_host_set_mode(int mode)
{
    char path[512];

    snprintf(path, sizeof(path), "%s/%s", data_root,
             mode == 0 ? "classic" : "enhanced");
    /* Classic never falls back to the merged root: it would pick up
     * Enhanced artwork. */
    if (mode == 0) return load_asset_set(path, 1);
    if (load_asset_set(path, 0) == 0) return 0;

    /* Development cards from before the split remain usable. */
    return load_asset_set(data_root, 0);
}

void zombie_host_deinit(int unused)
{
    (void)unused;
    if (audio_active) hwaudio_deinit();
    if (display_active) hwdisp_deinit();
    release_assets();
    release_waves();
}

/* The named file in the data folder, as text. Reads up to size - 1 bytes, ends
 * them with a NUL and returns how many, or -1 if the file cannot be opened. */
int zombie_host_file_read(char *name, char *buffer, int size)
{
    char path[512];
    FILE *file;
    size_t count;
    if (size < 1) return -1;
    snprintf(path, sizeof(path), "%s/%s", data_root[0] ? data_root : ".", name);
    file = fopen(path, "r");
    if (!file) return -1;
    count = fread(buffer, 1, (size_t)size - 1, file);
    fclose(file);
    buffer[count] = 0;
    return (int)count;
}

/* Replaces the named file in the data folder with text. Returns 0, or -1 if
 * the file cannot be written. */
int zombie_host_file_write(char *name, char *text)
{
    char path[512];
    FILE *file;
    int result;
    snprintf(path, sizeof(path), "%s/%s", data_root[0] ? data_root : ".", name);
    file = fopen(path, "w");
    if (!file) return -1;
    result = fputs(text, file) < 0 ? -1 : 0;
    if (fclose(file) != 0) result = -1;
    return result;
}

void zombie_host_set_volumes(int sound, int music, int global)
{
    if (sound < 0) sound = 0;
    if (sound > 5) sound = 5;
    if (music < 0) music = 0;
    if (music > 5) music = 5;
    if (global < 0) global = 0;
    if (global > 5) global = 5;
    sound_volume = sound;
    music_volume = music;
    global_volume = global;
}

unsigned int zombie_host_keys(int unused)
{
    (void)unused;
    return joykey_read();
}

unsigned int zombie_host_time_ms(int unused)
{
    struct timespec ts;
    (void)unused;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (unsigned int)(ts.tv_sec * 1000u + ts.tv_nsec / 1000000u);
}

void zombie_host_sleep(int milliseconds)
{
    if (milliseconds > 0) usleep((useconds_t)milliseconds * 1000u);
}

void zombie_host_sprite(int asset, int sx, int sy, int sw, int sh,
                        int dx, int dy, int flip)
{
    if (asset >= 0 && asset < ASSET_COUNT)
        draw_image(asset, sx, sy, sw, sh, dx, dy, flip);
}

/* The same, with a tint (1 warm, 2 cold, 3 sickly) for a mutation. */
void zombie_host_sprite_tinted(int asset, int sx, int sy, int sw, int sh,
                               int dx, int dy, int flip, int tint)
{
    if (asset >= 0 && asset < ASSET_COUNT)
        draw_image_tinted(asset, sx, sy, sw, sh, dx, dy, flip, tint);
}

/* A window of a sheet in one colour, wherever the sheet is not transparent:
 * the original game's font is drawn this way. */
void zombie_host_glyph(int asset, int sx, int sy, int sw, int sh,
                       int dx, int dy, int color)
{
    const image_t *image;
    int px, py;
    if (asset < 0 || asset >= ASSET_COUNT) return;
    image = &assets[asset];
    if (!image->pixels) return;
    for (py = 0; py < sh; py++) {
        int row = sy + py;
        if (row >= image->h) break;
        if (row < 0) continue;
        for (px = 0; px < sw && sx + px < image->w; px++) {
            if (sx + px >= 0 &&
                image->pixels[row * image->w + sx + px] != transparent)
                fill_rect(dx + px, dy + py, 1, 1, (unsigned short)color);
        }
    }
}

void zombie_host_fill(int x, int y, int w, int h, int color)
{
    fill_rect(x, y, w, h, (unsigned short)color);
}

void zombie_host_layer_reset(int asset)
{
    int i, x, y;
    if (asset >= 0 && asset < ASSET_COUNT && assets[asset].pixels &&
        assets[asset].w == GAME_W && assets[asset].h == GAME_H) {
        memcpy(layer, assets[asset].pixels, sizeof(layer));
    } else {
        for (i = 0; i < GAME_W * GAME_H; i++) layer[i] = transparent;
    }
    for (y = 0; y < GAME_H; y++) {
        for (x = 0; x < GAME_W && layer[y * GAME_W + x] != transparent; x++) {}
        layer_row_solid[y] = x == GAME_W;
    }
}

/* While set, stamps only touch this rectangle of the layer. */
static int clip_on, clip_x0, clip_y0, clip_x1, clip_y1;

/* Copies a rectangle of a full-screen asset back into the layer, undoing any
 * stamps there, and clips later stamps to it until unclipped. Rows that were
 * solid stay solid: only rows inside the rectangle change, and they are
 * rechecked. */
void zombie_host_layer_restore(int asset, int x, int y, int w, int h)
{
    int row, column;
    clip_on = 1;
    clip_x0 = x < 0 ? 0 : x;
    clip_y0 = y < 0 ? 0 : y;
    clip_x1 = x + w > GAME_W ? GAME_W : x + w;
    clip_y1 = y + h > GAME_H ? GAME_H : y + h;
    if (asset < 0 || asset >= ASSET_COUNT || !assets[asset].pixels ||
        assets[asset].w != GAME_W || assets[asset].h != GAME_H ||
        clip_x0 >= clip_x1) return;
    for (row = clip_y0; row < clip_y1; row++) {
        memcpy(layer + row * GAME_W + clip_x0,
               assets[asset].pixels + row * GAME_W + clip_x0,
               (size_t)(clip_x1 - clip_x0) * sizeof(*layer));
        for (column = 0; column < GAME_W &&
             layer[row * GAME_W + column] != transparent; column++) {}
        layer_row_solid[row] = column == GAME_W;
    }
}

void zombie_host_layer_unclip(int unused)
{
    (void)unused;
    clip_on = 0;
}

void zombie_host_layer_stamp(int asset, int sx, int sy, int sw, int sh,
                             int dx, int dy, int flip)
{
    if (asset < 0 || asset >= ASSET_COUNT) return;
    if (clip_on) {
        /* Trim the destination, and move the source window to match. A
         * flipped copy reads right to left, so its sides swap. */
        int left = clip_x0 > dx ? clip_x0 - dx : 0;
        int right = dx + sw > clip_x1 ? dx + sw - clip_x1 : 0;
        int top = clip_y0 > dy ? clip_y0 - dy : 0;
        int bottom = dy + sh > clip_y1 ? dy + sh - clip_y1 : 0;
        if (left + right >= sw || top + bottom >= sh) return;
        sx += flip ? right : left;
        sw -= left + right;
        dx += left;
        sy += top;
        sh -= top + bottom;
        dy += top;
    }
    blit_image(layer, asset, sx, sy, sw, sh, dx, dy, flip, 0);
}

/* Draws the layer, at half brightness when shade is set. */
void zombie_host_layer_draw(int shade)
{
    int x, y;
    for (y = 0; y < GAME_H; y++) {
        const unsigned short *from = layer + y * GAME_W;
        unsigned short *to = framebuffer + y * GAME_W;
        if (!shade && layer_row_solid[y]) {
            memcpy(to, from, GAME_W * sizeof(*to));
        } else if (!shade) {
            for (x = 0; x < GAME_W; x++)
                if (from[x] != transparent) to[x] = from[x];
        } else {
            for (x = 0; x < GAME_W; x++)
                if (from[x] != transparent)
                    to[x] = (unsigned short)((from[x] >> 1) & 0x7bef);
        }
    }
}

void zombie_host_present(int unused)
{
    (void)unused;
    if (display_active) hwdisp_present(framebuffer, GAME_W, GAME_H, GAME_W * 2);
}

static int tone_frames[4];
static unsigned int tone_phase[4];
static unsigned int tone_step[4];

static void audio_tone(int id)
{
    static const unsigned int steps[4] = { 382293, 510417, 680891, 255208 };
    int slot = id & 3;
    tone_frames[slot] = id == 0 ? 2400 : 7200;
    tone_phase[slot] = 0;
    tone_step[slot] = steps[slot];
}

void zombie_host_sound(int id)
{
    if (audio_active && sound_volume > 0 && global_volume > 0) audio_tone(id);
}

/* Tops the ring up to a fixed cushion, so playback keeps pace with the
 * audio clock whatever the frame rate is. */
void zombie_host_audio_pump(int unused)
{
    static short buffer[AUDIO_MAX_FRAMES * 2];
    unsigned int queued = 0;
    int i, j, frames, sample, volume;
    (void)unused;
    if (!audio_active) return;
    hwaudio_get_stats(NULL, NULL, &queued);
    if (queued >= AUDIO_TARGET_FRAMES) return;
    frames = AUDIO_TARGET_FRAMES - (int)queued;
    if (frames > AUDIO_MAX_FRAMES) frames = AUDIO_MAX_FRAMES;
    volume = sound_volume * global_volume;
    for (i = 0; i < frames; i++) {
        sample = 0;
        for (j = 0; j < 4; j++) {
            if (tone_frames[j] > 0) {
                sample += (tone_phase[j] & 0x80000000u) ? 900 : -900;
                tone_phase[j] += tone_step[j];
                tone_frames[j]--;
            }
        }
        if (sample > 3000) sample = 3000;
        if (sample < -3000) sample = -3000;
        sample = (sample + mix_waves()) * volume / 25;
        buffer[i * 2] = (short)sample;
        buffer[i * 2 + 1] = (short)sample;
    }
    hwaudio_write(buffer, frames);
}
