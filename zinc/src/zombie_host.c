/*
 * Zombie Attack: the SF3500/H.OS host for the Zinc rewrite.
 *
 * Part of a modified version of Zombie Attack by Kamil Pawlowski (2009).
 * Copyright (C) 2026 AthruZ (Kryptikone316)
 * SPDX-License-Identifier: GPL-3.0-or-later
 * No warranty. See LICENSE and NOTICE.md.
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

static const char *const font_data[45] = {
    "01110100011000111111100011000110001", "11110100011000111110100011000111110",
    "01111100001000010000100001000001111", "11110100011000110001100011000111110",
    "11111100001000011110100001000011111", "11111100001000011110100001000010000",
    "01111100001000010111100011000101111", "10001100011000111111100011000110001",
    "11111001000010000100001000010011111", "00111000100001000010000100001001110",
    "10001100101010011000101001001010001", "10000100001000010000100001000011111",
    "10001110111010110101100011000110001", "10001110011010110011100011000110001",
    "01110100011000110001100011000101110", "11110100011000111110100001000010000",
    "01110100011000110001101011001001101", "11110100011000111110101001001010001",
    "01111100001000001110000011000111110", "11111001000010000100001000010000100",
    "10001100011000110001100011000101110", "10001100011000110001100010101000100",
    "10001100011000110101101011101110001", "10001100010101000100010101000110001",
    "10001100010101000100001000010000100", "11111000010001000100010001000011111",
    "01110100011000110001100011000101110", "00100011000010000100001000010001110",
    "01110100010000100010001000100011111", "11110000010000101110000010000111110",
    "00010001100101010010111110001000010", "11111100001000011110000010000111110",
    "01110100001000011110100011000101110", "11111000010001000100010000100001000",
    "01110100011000101110100011000101110", "01110100011000101111000010000101110",
    "00000001000010011111001000010000000", "00000000000000011111000000000000000",
    "00100001000010000100001000000000100",
    "00100001000000000000000000000000000", "00000000000000000000000000000000100",
    "01110100010000100010001000000000100",
    "00000001000000000000001000000000000", "00000000000000000000001000010001000",
    "00001000010001000100010001000010000"
};

static int font_index(char c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= '0' && c <= '9') return 26 + c - '0';
    if (c == '+') return 36;
    if (c == '-') return 37;
    if (c == '!') return 38;
    if (c == '\'') return 39;
    if (c == '.') return 40;
    if (c == '?') return 41;
    if (c == ':') return 42;
    if (c == ',') return 43;
    if (c == '/') return 44;
    return -1;
}

static void draw_text_color(int x, int y, const char *text, int scale,
                            unsigned short color)
{
    int i, row, col;
    for (i = 0; text[i]; i++) {
        int index = font_index(text[i]);
        if (index < 0) { x += 6 * scale; continue; }
        for (row = 0; row < 7; row++) {
            for (col = 0; col < 5; col++) {
                if (font_data[index][row * 5 + col] == '1')
                    fill_rect(x + col * scale, y + row * scale, scale, scale, color);
            }
        }
        x += 6 * scale;
    }
}

static void draw_text(int x, int y, const char *text, int scale)
{
    draw_text_color(x, y, text, scale, 0xffff);
}

static void draw_number(int x, int y, int value)
{
    char text[16];
    snprintf(text, sizeof(text), "%d", value);
    draw_text(x, y, text, 1);
}

static void draw_number_scaled(int x, int y, int value, int scale)
{
    char text[16];
    snprintf(text, sizeof(text), "%d", value);
    draw_text(x, y, text, scale);
}

static void draw_number_centered(int center_x, int y, int value, int scale)
{
    char text[16];
    int width;
    snprintf(text, sizeof(text), "%d", value);
    width = (int)strlen(text) * 6 * scale;
    draw_text(center_x - width / 2, y, text, scale);
}

static void draw_time_icon(int x, int y, int night)
{
    if (!night) {
        fill_rect(x + 5, y + 4, 8, 8, 0xffe0);
        fill_rect(x + 7, y, 4, 16, 0xffe0);
        fill_rect(x, y + 6, 18, 4, 0xffe0);
        fill_rect(x + 2, y + 2, 3, 3, 0xffe0);
        fill_rect(x + 13, y + 2, 3, 3, 0xffe0);
        fill_rect(x + 2, y + 11, 3, 3, 0xffe0);
        fill_rect(x + 13, y + 11, 3, 3, 0xffe0);
    } else {
        /* Cut a dark crescent from a pale moon using the known HUD color. */
        fill_rect(x + 4, y + 1, 11, 14, 0xffe0);
        fill_rect(x + 9, y, 9, 14, 0x2104);
        fill_rect(x + 3, y + 4, 4, 7, 0xffe0);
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

unsigned int zombie_host_settings_load(int unused)
{
    char path[512];
    FILE *file;
    int sound = 5, music = 5, global = 5, dialogue = 1;
    (void)unused;
    snprintf(path, sizeof(path), "%s/settings.cfg", data_root[0] ? data_root : ".");
    file = fopen(path, "r");
    if (file) {
        if (fscanf(file, "%d %d %d", &sound, &music, &global) != 3) {
            sound = music = global = 5;
            dialogue = 1;
        } else if (fscanf(file, "%d", &dialogue) != 1) {
            /* Three-field settings files predate the speech option. */
            dialogue = 1;
        }
        fclose(file);
    }
    if (sound < 0 || sound > 5) sound = 5;
    if (music < 0 || music > 5) music = 5;
    if (global < 0 || global > 5) global = 5;
    if (dialogue < 0 || dialogue > 1) dialogue = 1;
    sound_volume = sound;
    music_volume = music;
    global_volume = global;
    return (unsigned int)sound | ((unsigned int)music << 8) |
           ((unsigned int)global << 16) | ((unsigned int)dialogue << 24);
}

void zombie_host_settings_save(int sound, int music, int global, int dialogue)
{
    char path[512];
    FILE *file;
    zombie_host_set_volumes(sound, music, global);
    snprintf(path, sizeof(path), "%s/settings.cfg", data_root[0] ? data_root : ".");
    file = fopen(path, "w");
    if (!file) return;
    if (dialogue < 0 || dialogue > 1) dialogue = 1;
    fprintf(file, "%d %d %d %d\n", sound_volume, music_volume, global_volume,
            dialogue);
    fclose(file);
}

static void read_high_scores(int *classic, int *enhanced)
{
    char path[512];
    FILE *file;
    *classic = 0;
    *enhanced = 0;
    snprintf(path, sizeof(path), "%s/highscores.cfg", data_root[0] ? data_root : ".");
    file = fopen(path, "r");
    if (!file) return;
    if (fscanf(file, "%d %d", classic, enhanced) != 2) {
        *classic = 0;
        *enhanced = 0;
    }
    fclose(file);
    if (*classic < 0) *classic = 0;
    if (*enhanced < 0) *enhanced = 0;
}

static void write_high_scores(int classic, int enhanced)
{
    char path[512];
    FILE *file;
    snprintf(path, sizeof(path), "%s/highscores.cfg", data_root[0] ? data_root : ".");
    file = fopen(path, "w");
    if (!file) return;
    fprintf(file, "%d %d\n", classic, enhanced);
    fclose(file);
}

unsigned int zombie_host_high_score_load(int mode)
{
    int classic;
    int enhanced;
    read_high_scores(&classic, &enhanced);
    return (unsigned int)(mode == 0 ? classic : enhanced);
}

void zombie_host_high_score_save(int mode, int score)
{
    int classic;
    int enhanced;
    if (score < 0) score = 0;
    read_high_scores(&classic, &enhanced);
    if (mode == 0) {
        if (score > classic) classic = score;
    } else if (mode == 1) {
        if (score > enhanced) enhanced = score;
    } else {
        return;
    }
    write_high_scores(classic, enhanced);
}

void zombie_host_high_score_reset(int mode)
{
    int classic;
    int enhanced;
    read_high_scores(&classic, &enhanced);
    if (mode == 0) classic = 0;
    else if (mode == 1) enhanced = 0;
    else return;
    write_high_scores(classic, enhanced);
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

/* The original 7x14 font from data/classic/font.bmp, laid out as in
 * s_font.c. */
#define CLASSIC_CHAR_W 7
#define CLASSIC_CHAR_H 14

static void draw_classic_char(char c, int x, int y, unsigned short color)
{
    static const char *const rows[3] = {
        "QWERTYUIOPASDFGHJKLZXCVBNM",
        "qwertyuiopasdfghjklzxcvbnm",
        "1234567890!?()<>,.;:'\"@-=_+/"
    };
    const image_t *image = &assets[ASSET_FONT];
    int row, px, py;

    if (!image->pixels || !c) return;
    for (row = 0; row < 3; row++) {
        const char *found = strchr(rows[row], c);
        int sx;
        if (!found) continue;
        sx = (int)(found - rows[row]) * CLASSIC_CHAR_W;
        for (py = 0; py < CLASSIC_CHAR_H; py++) {
            int sy = row * CLASSIC_CHAR_H + py;
            if (sy >= image->h) break;
            for (px = 0; px < CLASSIC_CHAR_W && sx + px < image->w; px++) {
                if (image->pixels[sy * image->w + sx + px] != transparent)
                    fill_rect(x + px, y + py, 1, 1, color);
            }
        }
        return;
    }
}

int zombie_host_text(char *text, int x, int y, int color)
{
    int i;
    for (i = 0; text[i]; i++) {
        draw_classic_char(text[i], x, y, (unsigned short)color);
        x += CLASSIC_CHAR_W;
    }
    return x;
}

void zombie_host_text_centered(char *text, int center_x, int y, int color)
{
    int width = (int)strlen(text) * CLASSIC_CHAR_W + 1;
    zombie_host_text(text, center_x - width / 2, y, color);
}

int zombie_host_number(int value, int x, int y, int color)
{
    char text[16];
    snprintf(text, sizeof(text), "%d", value);
    return zombie_host_text(text, x, y, color);
}

void zombie_host_yeti(int x, int y)
{
    draw_image(ASSET_YETI, 0, 0, 40, 48, x - 20, y - 48, 0);
}

void zombie_host_farmer(int x, int y)
{
    /* Only the upper body is exposed; the lower sprite edge stays hidden
     * behind the tractor silhouette baked into the farm background. */
    draw_image(ASSET_FARMER, 0, 0, 32, 30, x - 16, y - 40, 0);
}

void zombie_host_laser(int x, int y, int direction, int stop_x)
{
    int start;
    int width;
    int beam_y = y - 46;
    if (direction == 0) {
        start = stop_x;
        width = x - stop_x;
    } else {
        start = x;
        width = stop_x - x;
    }
    if (width <= 0) return;
    fill_rect(start, beam_y - 1, width, 1, 0xf800);
    fill_rect(start, beam_y, width, 1, 0xfbe0);
}

void zombie_host_player(int x, int y, int frame, int direction, int state)
{
    int sx, sy, sw;
    if (state == 2) { sx = (frame & 1) * 57; sy = 146; sw = 57; }
    else if (state == 1) { sx = (frame & 7) * 48; sy = 0; sw = 48; }
    else { sx = (frame % 3) * 48; sy = 73; sw = 48; }
    draw_image(ASSET_COMMANDO, sx, sy, sw, 73, x - sw / 2, y - 73, direction == 0);
}

void zombie_host_player_status(int x, int y, int damage, int poison, int cripple,
                               int speed, int rapid)
{
    int slot = 0;
    int count = damage + poison + cripple + speed + rapid;
    int start = x - count * 12;
    if (damage) {
        draw_image(ASSET_STATUS_DAMAGE, 0, 0, 24, 24,
                   start + slot * 24, y - 98, 0);
        ++slot;
    }
    if (poison) {
        draw_image(ASSET_STATUS_POISON, 0, 0, 24, 24,
                   start + slot * 24, y - 98, 0);
        ++slot;
    }
    if (cripple) {
        draw_image(ASSET_STATUS_CRIPPLE, 0, 0, 24, 24,
                   start + slot * 24, y - 98, 0);
        ++slot;
    }
    if (speed) {
        draw_image(ASSET_STATUS_SPEED, 0, 0, 24, 24,
                   start + slot * 24, y - 98, 0);
        ++slot;
    }
    if (rapid) {
        draw_image(ASSET_STATUS_RAPID, 0, 0, 24, 24,
                   start + slot * 24, y - 98, 0);
    }
}

void zombie_host_zombie(int type, int mutation, int x, int y, int frame,
                        int dying, int hit, int direction)
{
    int sx, sy, sw;
    int tint = mutation;
    int asset = ASSET_ZOMBIE;
    int sh = 73;
    if (type >= 3) {
        if (type == 3) {
            asset = ASSET_ANIMAL_CHICKEN; sw = 32; sh = 32;
        } else if (type == 4) {
            asset = ASSET_ANIMAL_PIG; sw = 48; sh = 36;
        } else if (type == 5) {
            asset = ASSET_ANIMAL_SHEEP; sw = 56; sh = 42;
        } else if (type == 6) {
            asset = ASSET_ANIMAL_GOAT; sw = 52; sh = 40;
        } else if (type == 7) {
            asset = ASSET_ANIMAL_COW; sw = 64; sh = 48;
        } else if (type == 8) {
            asset = ASSET_ANIMAL_LLAMA; sw = 60; sh = 44;
        } else if (type == 9) {
            asset = ASSET_ANIMAL_UNICORN; sw = 64; sh = 48;
        } else {
            asset = ASSET_ANIMAL_CROW; sw = 32; sh = 32;
            sx = (frame & 1) * 32; sy = 0;
        }
        if (type != 10) { sx = 0; sy = 0; }
        // Refreshed animal sheets face right in their source art. Direction
        // 1 is right-facing in Zinc, so only the left-facing state flips.
        draw_image_tinted(asset, sx, sy, sw, sh,
                          x - sw / 2, y - sh, direction == 0, tint);
    } else {
        type %= 3;
        if (dying) { sx = (frame % 3) * 84; sy = type * 146 + 73; sw = 84; }
        else { sx = (frame & 1) * 48; sy = type * 146; sw = 48; }
        // The refreshed human zombie sheet follows the same right-facing
        // source convention as the animals and commando.
        draw_image_tinted(asset, sx, sy, sw, sh,
                          x - sw / 2, y - sh, direction == 0, tint);
    }
    if (hit) fill_rect(x - 3, y - 46, 6, 6, 0xf800);
}

void zombie_host_pickup(int type, int x, int y, int pulse)
{
    int asset;
    if (type == 0) asset = ASSET_PICKUP_HEALTH;
    else if (type == 1) asset = ASSET_PICKUP_DAMAGE;
    else if (type == 2) asset = ASSET_PICKUP_SPEED;
    else if (type == 3) asset = ASSET_PICKUP_RAPID;
    else asset = ASSET_PICKUP_AMMO;
    if (pulse) fill_rect(x - 14, y - 14, 28, 1, 0xffe0);
    draw_image(asset, 0, 0, 24, 24, x - 12, y - 12, 0);
}

void zombie_host_cow_pie(int x, int y, int pulse)
{
    if (pulse) fill_rect(x - 14, y - 10, 28, 1, 0x07e0);
    draw_image(ASSET_COW_PIE, 0, 0, 24, 16, x - 12, y - 8, 0);
}

void zombie_host_pig(int x, int y, int carried, int hit)
{
    draw_image(ASSET_RESCUE_PIG, 0, 0, 32, 28, x - 16, y - 28, 0);
    if (carried) fill_rect(x - 12, y - 31, 24, 2, 0xffe0);
    if (hit) fill_rect(x - 4, y - 30, 8, 5, 0xf800);
}

void zombie_host_wolf(int x, int y, int frame, int direction, int hit)
{
    draw_image(ASSET_WOLF, (frame & 1) * 64, 0, 64, 48,
               x - 32, y - 48, direction == 0);
    if (hit) fill_rect(x - 5, y - 36, 10, 6, 0xf800);
}

void zombie_host_dog(int x, int y, int frame, int direction,
                     int life, int max_life, int hit)
{
    int width = 0;
    draw_image(ASSET_DOG, (frame & 1) * 64, 0, 64, 40,
               x - 32, y - 40, direction == 0);
    /* A muted, two-pixel bar keeps the companion readable without becoming
     * a second HUD element. */
    fill_rect(x - 24, y - 53, 48, 3, 0x4208);
    if (max_life > 0 && life > 0) {
        width = 48 * life / max_life;
        fill_rect(x - 24, y - 53, width, 2, 0x25a5);
    }
    if (hit) fill_rect(x - 6, y - 31, 12, 6, 0xf800);
}

void zombie_host_bullet(int x, int y, int direction)
{
    /* The original 12x3 sheet contains two 6x3 red bullet frames:
     * right-facing at x=0 and left-facing at x=6.  Render the asset rather
     * than manufacturing direction-dependent colors. */
    draw_image(ASSET_BULLET, direction ? 0 : 6, 0, 6, 3,
               x - 3, y - 46, 0);
}

void zombie_host_hud(int score, int life, int level, int night, int count,
                     int rescue_active, int pigs_saved, int ammo, int ammo_max)
{
    fill_rect(0, 0, GAME_W, 39, 0x2104);
    draw_text(6, 4, "ZOMBIE ATTACK", 1);
    draw_text(170, 4, "AMMO", 1); draw_number_scaled(200, 4, ammo, 1);
    (void)ammo_max;
    draw_text(265, 4, "SCORE", 1); draw_number_scaled(302, 4, score, 1);
    draw_text(395, 4, "LIFE", 1); draw_number_scaled(425, 4, life, 1);
    draw_text(490, 4, "LVL", 1); draw_number_scaled(514, 4, level, 1);
    draw_time_icon(8, 22, night);
    if (rescue_active) {
        draw_text(95, 25, "PIG", 1);
        draw_number(119, 25, pigs_saved);
        draw_text(131, 25, "3", 1);
    } else {
        draw_text(32, 25, night ? "NIGHT" : "DAY", 1);
    }
    draw_text(560, 25, "Z", 1); draw_number(570, 25, count);
}

void zombie_host_launcher(int selected)
{
    static const char *labels[6] = {
        "PLAY CLASSIC GAME", "PLAY ENHANCED GAME", "SETTINGS",
        "HIGH SCORES", "HOW TO PLAY", "EXIT GAME"
    };
    int i;
    fill_rect(86, 44, 468, 392, 0x2104);
    fill_rect(91, 49, 458, 382, 0x51e0);
    draw_image(ASSET_ICON, 0, 0, 48, 48, 116, 68, 0);
    draw_text(190, 73, "ZOMBIE ATTACK", 2);
    draw_text(204, 105, "MAIN MENU", 2);
    for (i = 0; i < 6; i++) {
        int y = 130 + i * 38;
        if (i == selected) fill_rect(155, y - 5, 330, 31, 0x4208);
        draw_text(175, y, labels[i], 2);
    }
    draw_text(176, 365, "A SELECT   B BACK", 2);
    draw_text(170, 400, "SELECT START EXIT", 2);
}

void zombie_host_high_score_menu(int selected, int classic, int enhanced)
{
    static const char *labels[5] = {
        "CLASSIC BEST SCORE", "RESET CLASSIC SCORE", "ENHANCED BEST SCORE",
        "RESET ENHANCED SCORE", "BACK"
    };
    int i;
    fill_rect(96, 55, 448, 370, 0x2104);
    fill_rect(101, 60, 438, 360, 0x51e0);
    draw_text(254, 92, "HIGH SCORES", 2);
    for (i = 0; i < 5; i++) {
        int y = 135 + i * 48;
        if (i == selected) fill_rect(135, y - 5, 365, 31, 0x4208);
        draw_text(150, y, labels[i], 2);
        if (i == 0) draw_number_scaled(430, y - 1, classic, 2);
        else if (i == 2) draw_number_scaled(430, y - 1, enhanced, 2);
    }
    draw_text(174, 370, "A SELECT   B BACK", 2);
    draw_text(184, 398, "START ALSO BACK", 1);
}

void zombie_host_settings_menu(int selected, int sound, int music, int global,
                               int dialogue)
{
    static const char *labels[5] = {
        "SOUND VOLUME", "MUSIC VOLUME", "GLOBAL VOLUME", "ENHANCED SPEECH",
        "BACK"
    };
    int values[3] = { sound, music, global };
    int i;
    fill_rect(96, 55, 448, 370, 0x2104);
    fill_rect(101, 60, 438, 360, 0x51e0);
    draw_text(230, 92, "SETTINGS", 2);
    for (i = 0; i < 5; i++) {
        int y = 140 + i * 42;
        if (i == selected) fill_rect(145, y - 5, 350, 31, 0x4208);
        draw_text(164, y, labels[i], 2);
        if (i < 3) draw_number_scaled(455, y - 1, values[i], 2);
        else if (i == 3) draw_text(455, y, dialogue ? "ON" : "OFF", 2);
    }
    draw_text(155, 365, "LEFT RIGHT CHANGE", 2);
    draw_text(174, 385, "A B BACK", 2);
    draw_text(145, 405, "MUSIC IS STORED FOR FUTURE", 1);
}

/* The 5x7 menu font, for screens that Zinc lays out. */
void zombie_host_label(char *text, int x, int y, int scale)
{
    draw_text(x, y, text, scale);
}

void zombie_host_label_colour(char *text, int x, int y, int scale, int color)
{
    draw_text_color(x, y, text, scale, (unsigned short)color);
}

int zombie_host_label_number(int value, int x, int y, int scale, int color)
{
    char text[16];
    snprintf(text, sizeof(text), "%d", value);
    draw_text_color(x, y, text, scale, (unsigned short)color);
    return x + (int)strlen(text) * 6 * scale;
}

void zombie_host_label_centered(char *text, int center_x, int y, int scale)
{
    /* Each glyph is five columns wide with one column between glyphs. */
    int width = ((int)strlen(text) * 6 - 1) * scale;
    draw_text(center_x - width / 2, y, text, scale);
}

typedef struct {
    const char *line_one;
    const char *line_two;
} dialogue_t;

static const dialogue_t dialogue_lines[203] = {
    { "", "" },
    { "YOU WALKED IN!", "NOW WALK IT OFF" },
    { "BACK TO THE GRAVE", "NO AUTOGRAPHS" },
    { "FERAL SPEED", "ZERO SURVIVAL" },
    { "FAST MOVE", "SLOW EXIT" },
    { "HEAVY METAL", "LIGHTS OUT" },
    { "TANKS FOR NOTHING", "YOUR ARMOR IS GONE" },
    { "FRIED CHICKEN", "COMING RIGHT UP" },
    { "THAT CHICKEN", "CAME HOME TO DIE" },
    { "PIG DOWN", "BACON THEATER" },
    { "BACON MEETS BULLETS", "BREAKFAST IS READY" },
    { "BAAAAAD TIME!", "YOU ARE DEAD" },
    { "WOOL BE SEEING YOU", "NOT" },
    { "SHEAR DOMINATION", "BYE BYE SHEEP" },
    { "GOAT TO ADMIT", "THAT HURT" },
    { "YOU BLEAT", "THE WRONG COMMANDO" },
    { "MOOOVE ALONG", "NOTHING TO SEE" },
    { "THAT COW", "WAS A BULLSEYE" },
    { "LLAMA TELL YOU", "THAT WAS UGLY" },
    { "BAD HAIR DAY", "WORSE ENDING" },
    { "A UNICORN!", "IN A ZOMBIE FARM" },
    { "RAINBOWS AND RAGE", "WHAT A DAY" },
    { "THAT HORN", "NEEDS TO GO" },
    { "CROW CONTROL", "ENGAGED" },
    { "DARK WINGS", "BAD IDEA" },
    { "BIG BAD WOLF!", "WRONG FARM" },
    { "RED RIDING HOOD", "LEFT THE BUILDING" },
    { "FUR FLYING", "INCOMING" },
    { "BIG BAD MISS", "WOLF DOWN" },
    { "ONE DEAD WOLF", "STAY DOWN" },
    { "GOODBYE WOLF", "RUN ALONG NOW" },
    { "EASY LITTLE PIGGY", "TO THE BARN" },
    { "HANG ON", "BACON EXPRESS" },
    { "NO WOLF", "GETS YOU TODAY" },
    { "SAFE IN THE BARN", "KEEP MOVING" },
    { "PIGGY SECURED", "NICE WORK COMMANDO" },
    { "LET THE CHIPS FALL", "CROWS BEWARE" },
    { "WOOD CHIPS", "ZOMBIE SPLINTERS" },
    { "GROOVY!", "DEADITE LAWN CARE" },
    { "ASH WOULD APPROVE", "MOW THEM DOWN" },
    { "EVIL LAWN", "CLEANUP COMPLETE" },
    { "GET HIM LASSIE!", "ERRR BINGO" },
    { "WHATEVER YOUR NAME", "SIC EM BUDDY" },
    { "MORE BULLETS!", "MORE PROBLEMS" },
    { "AMMO ACQUIRED", "KEEP FIRING" },
    { "TURN UP THE HEAT", "ZOMBIES MELT" },
    { "DAMAGE BOOST", "NOW WE TALK" },
    { "FREE HEALTH", "THANKS FARM" },
    { "PATCHED UP", "BACK TO WORK" },
    { "GOTTA GO FAST", "ZOMBIES HATE IT" },
    { "SPEED BOOST", "CATCH ME NOW" },
    { "RAPID FIRE", "LOUD AND PROUD" },
    { "MORE LEAD", "LESS DEAD" },
    { "SQUIRREL SIGHTED", "BAD NUTS INCOMING" },
    { "NUTS TO YOU", "KEEP YOUR HEAD DOWN" },
    { "DON'T HAVE A COW!", "WAIT..." },
    { "THAT COW", "IS HAVING A BAD DAY" },
    { "STOP CHICKEN ME OUT...", "IT'S CREEPY" },
    { "THAT CHICKEN", "IS NO JOKE" },
    { "THE WRONG MOVIE", "FOR YOU WALKER" },
    { "RUNNING ON EMPTY", "LIKE YOUR FUTURE" },
    { "BIG GUY", "BIGGER TARGET" },
    { "BAD POULTRY", "GOOD AIM" },
    { "HAMMER TIME", "NO HAM REQUIRED" },
    { "LAMB TO SLAUGHTER", "CUT TO CREDITS" },
    { "GOATTA GO", "THE EXIT IS CLOSED" },
    { "FARM TO TABLE", "TABLE FOR ONE" },
    { "NO PROB-LLAMA", "PROBLEM SOLVED" },
    { "YOUR RAINBOW", "HAS BEEN CANCELED" },
    { "BIRD BRAINS", "MEET BULLETS" },
    { "WHY DID THE COW", "CROSS THE ROAD!" },
    { "TO GET TO THE", "OTHER SIDE!" },
    { "WHAT DO YOU CALL", "A SLEEPY BULL!" },
    { "A BULL-DOZER!", "YOU ARE WELCOME!" },
    { "WHY DID THE SCARECROW", "WIN AN AWARD!" },
    { "HE WAS OUTSTANDING", "IN HIS FIELD!" },
    { "I TRIED TO", "CATCH SOME FOG!" },
    { "I MIST", "THE FARM!" },
    { "RED RIDING HOOD", "IS NOT HERE" },
    { "GRANDMA", "IS ON VACATION" },
    { "THE WOLF", "ATE THE SCRIPT" },
    { "NO RED CAPE", "NO PROBLEM" },
    { "I BROUGHT", "THE BASKET CASE" },
    { "FAIRY TALE", "FARM FAIL" },
    { "WHY DID THE CHICKEN CROSS THE FARM?", "WE'LL NEVER KNOW NOW THAT YOU'RE DEAD!" },
    { "TOTES MA'GOATS.", "YOU'RE GOING TO MAKE A LOVELY TOTE!" },
    { "OH GREAT...", "LLAMA DRAMA..." },
    { "YOU EVER NOTICE A CHICKEN", "ALWAYS KNOWS TOO MUCH" },
    { "THIS ONE KNOWS WHAT I DID", "I'M NOT TELLING" },
    { "GOOD NEWS: NO WITNESSES", "BAD NEWS: MORE CHICKENS" },
    { "MY OLD INSTRUCTOR SAID", "PATIENCE WAS A VIRTUE" },
    { "HE ALSO SAID NEVER TRUST", "A PIG WITH GLOWING EYES" },
    { "I SHOULD'VE LISTENED", "TO THE SECOND PART" },
    { "FIRST DAY ON THE FARM", "I ASKED FOR A DESK" },
    { "THEY GAVE ME A RIFLE", "AND A SHORT BRIEFING" },
    { "BEST CAREER MOVE", "WORST EMPLOYEE BENEFITS" },
    { "THE SCARECROW AND I", "HAVE AN UNDERSTANDIN'" },
    { "HE HANDLES THE CROWS", "I HANDLE EVERYTHING ELSE" },
    { "TEAMWORK MAKES THE", "NIGHTMARE WORK" },
    { "THE BARN DOOR CREAKED", "I SAID THAT'S PROBABLY FINE" },
    { "THEN SOMETHING GROANED", "I SAID PROBABLY NOT" },
    { "MY JUDGMENT IS", "STILL UNDER REVIEW" },
    { "THEY SAY ZOMBIES HAVE", "NO SENSE OF HUMOR" },
    { "I TOLD ONE A JOKE", "IT JUST STARED" },
    { "TO BE FAIR, IT WAS", "A DEAD AUDIENCE" },
    { "THE MANUAL SAYS CONSERVE", "EVERY ROUND" },
    { "THE MANUAL NEVER MET", "THIS MANY ZOMBIES" },
    { "I'M EDITING THE MANUAL", "WITH BULLET HOLES" },
    { "WHEN NIGHT FALLS", "THE FARM GETS QUIET" },
    { "THAT'S WHEN THE WORST", "THINGS START MAKING PLANS" },
    { "GOOD THING I BROUGHT", "A LOUD SOLUTION" },
    { "THE SCORE KEEPS CLIMBING", "SO DOES MY REPUTATION" },
    { "THEY BROUGHT NUMBERS", "I BROUGHT TALENT" },
    { "IF THIS IS A TEST", "I AM THE ANSWER" },
    { "THEY HAVE THE ADVANTAGE", "THEY'RE STILL LOSIN'" },
    { "REMEMBER THIS MOMENT", "I CERTAINLY WILL" },
    { "THEY SHOULD WRITE THIS DOWN", "I'M MAKIN' HISTORY" },
    { "THE COMMANDO HANDBOOK", "HAS A FARM DEFENSE CHAPTER" },
    { "PAGE ONE SAYS RUN", "PAGE TWO SAYS SHOOT" },
    { "PAGE THREE IS JUST", "A PICTURE OF A BOOT" },
    { "IF THIS WERE A MOVIE", "THE MUSIC WOULD SWELL" },
    { "THE HERO WOULD SAY", "SOMETHIN' MEMORABLE" },
    { "I'M BUSY SHOOTIN'", "PLEASE IMPROVISE" },
    { "TAKE THAT!", "AND THAT!" },
    { "EAT LEAD...", "OR AT LEAST IT MIGHT BE LEAD" },
    { "OW! THAT WAS RUDE", "TRY IT AGAIN" },
    { "YOU HIT ME?", "BIG MISTAKE" },
    { "HEY! WATCH THE UNIFORM", "THIS IS CUSTOM" },
    { "I'VE HAD WORSE", "NOT MANY TIMES" },
    { "POISON? REALLY?", "THAT'S JUST CHEATING" },
    { "A FARM HAZARD?", "I HATE THIS JOB" },
    { "HANG IN THERE, BUDDY", "FALL BACK" },
    { "GOOD DOG, BAD TIMING", "GET TO THE FENCE" },
    { "TAKE FIVE, BUDDY", "I'LL COVER YOU" },
    { "BINGO, RETREAT!", "THAT'S AN ORDER" },
    { "BULLETS!", "FOR MY GUN!" },
    { "AMMO FOUND", "MATH PROBLEM SOLVED" },
    { "BIGGER DAMAGE", "SMALLER ZOMBIES" },
    { "MORE POWER", "LESS SURVIVAL" },
    { "HEALTH PICKUP", "BECAUSE I LIKE LIVING" },
    { "MEDICINE!", "THE FARM HAS A DOCTOR" },
    { "SPEED BOOST", "NOW WITH MORE SPEED" },
    { "I'M QUICKER", "THEY'RE STILL DEAD" },
    { "FASTER SHOOTING", "MORE NOISE!" },
    { "RAPID FIRE", "SUBTLETY IS OVERRATED" },
    { "YOU WANTED THIS?", "TOO SLOW, CORPSE" },
    { "FINDERS KEEPERS", "ZOMBIES GET NOTHING" },
    { "THANKS FOR LEAVING THIS", "DON'T EXPECT A TIP" },
    { "THIS IS MINE NOW", "FILE A COMPLAINT" },
    { "YOU WERE GOING TO USE THIS?", "ADORABLE" },
    { "I'LL TAKE THAT", "YOU TAKE THE EXIT" },
    { "THAT BARN LOOKS QUIET", "WHICH IS NEVER GOOD" },
    { "NICE TREE", "SHAME ABOUT THE NUTS" },
    { "THE FENCE IS BROKEN", "LIKE MY WEEKEND" },
    { "MOON'S UP", "TROUBLE CLOCKED IN" },
    { "SUN'S OUT", "ZOMBIES OUT TOO" },
    { "CROPS LOOK FINE", "THEY'RE THE ONLY THING" },
    { "THAT BARN DOOR", "HAS TERRIBLE TIMING" },
    { "SCENIC FARM", "UNSCENIC DEAD THINGS" },
    { "A RADIO MIGHT HAVE BEEN NICE", "JUST SAYING" },
    { "NO MUSIC? NO PROBLEM", "I BROUGHT MY OWN DRUMS" },
    { "SILENCE IS GOLDEN", "ESPECIALLY WHEN IT'S FREE" },
    { "THIS WOULD USE A SOUNDTRACK", "BUT THE BUDGET SAID NO" },
    { "CUT! WHO SAID CUT?", "I'M NOT DONE SHOOTING" },
    { "DIRECTOR, I NEED", "MORE ZOMBIES" },
    { "NO, THAT WASN'T", "A STUNT DOUBLE" },
    { "TELL THE DIRECTOR", "I WANT TOP BILLING" },
    { "THAT TAKE WAS PERFECT", "DO IT AGAIN? NO." },
    { "I CAN'T HEAR THE DIRECTOR", "HE'S FICTIONAL" },
    { "THIS IS A FARM", "NOT A NORMAL LAST STAND" },
    { "IF THIS IS MY LAST DAY", "I'M SPENDING IT LOUD" },
    { "THE ODDS ARE TERRIBLE", "MY OUTFIT ISN'T" },
    { "THEY CALL IT OVERKILL", "I CALL IT JOB SECURITY" },
    { "A HERO NEEDS AN EXIT", "I PREFER A FINAL SCENE" },
    { "I SHOULD BE WORRIED", "I'M HAVING TOO MUCH FUN" },
    { "NO ONE LEFT TO IMPRESS", "I'LL IMPRESS MYSELF" },
    { "WHEN THIS IS OVER", "SOMEONE BUY THE FARM A RADIO" },
    { "EVEN THE CROWS HAVE THE BUG?", "SIGH..." },
    { "THIS WASN'T IN", "THE JOB DESCRIPTION" },
    { "I SIGNED UP FOR ZOMBIES", "NOT FARM ANIMALS" },
    { "NO ONE MENTIONED", "COMBAT LIVESTOCK" },
    { "I'M A COMMANDO", "NOT A BARNHAND" },
    { "MY TRAINING COVERED", "EVERYTHING BUT GOATS" },
    { "WHO AUTHORIZED", "THE UNDEAD MENAGERIE" },
    { "NO HORSES?", "DID THEY READ THE SCRIPT?" },
    { "WHY DOES THAT TRACTOR NEVER MOVE?", "IS IT ON BREAK?" },
    { "IS THAT A YETI OVER THERE?", "HEY, LOOK!" },
    { "DANG... DIDN'T WORK.", "WORTH A TRY." },
    { "BACK TO SHOOTING", "PLAN B IS BULLETS" },
    { "IF YOU GUYS COUNT YOURSELVES", "DO YOU FALL ASLEEP? GUESS NOT." },
    /* 190-192 coyote, 193-195 rabbit, 196 first coyote of a run. */
    { "BAD DOG!", "VERY BAD DOG" },
    { "NIGHT SHIFT'S OVER", "FOR YOU, COYOTE" },
    { "GO SCAVENGE", "SOMEWHERE ELSE" },
    { "HARE TODAY", "GONE TOMORROW" },
    { "HOP OFF", "PERMANENTLY" },
    { "NOT SO LUCKY", "THOSE FEET" },
    { "COYOTES?", "HERE COMES THE NIGHT SHIFT" },
    /* 197 a coyote calls another, 198 first rabbit birth of a run. */
    { "DID THAT COYOTE JUST", "PHONE A FRIEND?" },
    { "DON'T TELL ME", "THEY MULTIPLY" },
    /* 199 the unicorn's stare. */
    { "SO... SPARKLY...", "NO! BAD UNICORN!" },
    /* 200-202 wound back by the yeti. */
    { "HANG ON.", "DIDN'T I JUST DIE?" },
    { "I OWE THAT YETI", "A VERY BIG ONE" },
    { "I'VE BEEN HERE BEFORE.", "NOT DYING TWICE." }
};

/* Bubble text is drawn at twice the font size and wrapped to this width, which
 * keeps the longest line from spreading across the screen. */
#define BUBBLE_COLUMNS 28
#define BUBBLE_ROWS 4
#define BUBBLE_ROW_HEIGHT 18

static int wrap_bubble_text(const char *text,
                            char rows[BUBBLE_ROWS][BUBBLE_COLUMNS + 1],
                            int count)
{
    while (*text && count < BUBBLE_ROWS) {
        int length = (int)strlen(text);
        if (length > BUBBLE_COLUMNS) {
            length = BUBBLE_COLUMNS;
            while (length > 0 && text[length] != ' ') length--;
            if (length == 0) length = BUBBLE_COLUMNS;
        }
        memcpy(rows[count], text, (size_t)length);
        rows[count][length] = 0;
        count++;
        text += length;
        while (*text == ' ') text++;
    }
    return count;
}

void zombie_host_dialogue(int id, int x, int y)
{
    char rows[BUBBLE_ROWS][BUBBLE_COLUMNS + 1];
    int count, i, columns = 0;
    int width, height, left, top;
    if (id <= 0 || id >= (int)(sizeof(dialogue_lines) / sizeof(dialogue_lines[0])))
        return;
    count = wrap_bubble_text(dialogue_lines[id].line_one, rows, 0);
    count = wrap_bubble_text(dialogue_lines[id].line_two, rows, count);
    for (i = 0; i < count; i++) {
        if ((int)strlen(rows[i]) > columns) columns = (int)strlen(rows[i]);
    }
    width = columns * 12 - 2 + 20;
    if (width < 150) width = 150;
    height = count * BUBBLE_ROW_HEIGHT + 10;
    left = x - width / 2;
    if (left < 5) left = 5;
    if (left + width > GAME_W - 5) left = GAME_W - 5 - width;
    /* The bubble grows upwards, clear of the status icons over the head. */
    top = y - 107 - height;
    if (top < 42) top = 42;
    fill_rect(left, top, width, height, 0x0000);
    fill_rect(left + 2, top + 2, width - 4, height - 4, 0xffe0);
    for (i = 0; i < count; i++) {
        draw_text_color(left + 10, top + 8 + i * BUBBLE_ROW_HEIGHT, rows[i], 2,
                        0x0000);
    }
    fill_rect(x - 5, top + height, 10, 3, 0x0000);
    fill_rect(x - 2, top + height + 3, 4, 3, 0x0000);
}

void zombie_host_mower(int x, int y, int direction)
{
    draw_image(ASSET_MOWER, 0, 0, 64, 32, x - 32, y - 32, direction == 0);
    fill_rect(x - 34, y - 3, 68, 2, 0x07e0);
}

void zombie_host_chipper(int x, int y, int direction)
{
    draw_image(ASSET_CHIPPER, 0, 0, 64, 32, x - 32, y - 32, direction == 0);
}

void zombie_host_squirrel(int x, int y, int frame, int direction)
{
    draw_image(ASSET_SQUIRREL, (frame & 1) * 48, 0, 48, 40,
               x - 24, y - 40, direction == 0);
}

void zombie_host_bad_nut(int x, int y, int pulse)
{
    if (pulse) fill_rect(x - 10, y - 10, 20, 1, 0x87e0);
    draw_image(ASSET_BAD_NUT, 0, 0, 16, 16, x - 8, y - 8, 0);
}

void zombie_host_pause(int selected, int upgrade_waiting)
{
    const char *labels[3];
    int count = 0;
    int i;
    labels[count++] = "RESUME";
    if (upgrade_waiting) labels[count++] = "CHOOSE UPGRADE";
    labels[count++] = "EXIT TO MAIN MENU";
    fill_rect(175, 150, 290, 190, 0x0000);
    draw_text(260, 166, "PAUSED", 2);
    for (i = 0; i < count; i++) {
        int y = 205 + i * 34;
        if (i == selected) fill_rect(195, y - 7, 250, 28, 0x4208);
        /* The long final entry is set small so it fits the panel. */
        if (i == count - 1) draw_text(215, y + 3, labels[i], 1);
        else draw_text(215, y, labels[i], 2);
    }
    draw_text(205, 318, "A SELECT", 1);
    draw_text(305, 318, "START RESUME", 1);
}

/* Enhanced only: a cancelled level-up offer is kept until it is taken. */
void zombie_host_upgrade_waiting(int unused)
{
    (void)unused;
    draw_text_color(225, 25, "UPGRADE WAITING: PRESS START", 1, 0xffe0);
}

void zombie_host_game_over(int score, int selected)
{
    static const char *labels[2] = { "TRY AGAIN", "EXIT TO MAIN MENU" };
    int i;
    fill_rect(130, 145, 380, 240, 0x0000);
    draw_text(266, 165, "GAME OVER", 2);
    draw_text(290, 205, "SCORE", 2);
    draw_number_centered(320, 230, score, 2);
    for (i = 0; i < 2; i++) {
        int y = 275 + i * 30;
        if (i == selected) fill_rect(200, y - 3, 240, 21, 0x4208);
        draw_text(220, y, labels[i], 1);
    }
    draw_text(238, 350, "A SELECT", 1);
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
