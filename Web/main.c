#include <emscripten.h>
#include <Core/gb.h>

#define SCREEN_WIDTH 160
#define SCREEN_HEIGHT 144
#define MAX_SAMPLES 16384
#define TICKS_PER_CLOCK 2

GB_gameboy_t gb;
uint32_t pixels[SCREEN_WIDTH * SCREEN_HEIGHT];
GB_sample_t samples[MAX_SAMPLES];
unsigned sample_count;
bool vblank_occurred;

const unsigned char boot_rom[] = {
    #embed "cgb_boot.bin"
};

const unsigned char rom[] = {
    #embed "game.gbc"
};

uint32_t rgb_encode(GB_gameboy_t *gb, uint8_t r, uint8_t g, uint8_t b)
{
    return 0xFF000000 | (b << 16) | (g << 8) | r;
}

void on_vblank(GB_gameboy_t *gb, GB_vblank_type_t type)
{
    vblank_occurred = true;
}

void push_sample(GB_gameboy_t *gb, GB_sample_t *sample)
{
    if (sample_count == MAX_SAMPLES) {
        return;
    }

    samples[sample_count] = *sample;
    sample_count++;
}

EMSCRIPTEN_KEEPALIVE void gb_start(unsigned sample_rate)
{
    GB_init(&gb, GB_MODEL_CGB_E);
    GB_load_boot_rom_from_buffer(&gb, boot_rom, sizeof(boot_rom));
    GB_load_rom_from_buffer(&gb, rom, sizeof(rom));

    // Pacing is done by hand
    GB_set_turbo_mode(&gb, true, true);

    GB_set_vblank_callback(&gb, on_vblank);
    GB_set_pixels_output(&gb, pixels);
    GB_set_rgb_encode_callback(&gb, rgb_encode);
    GB_set_color_correction_mode(&gb, GB_COLOR_CORRECTION_MODERN_BALANCED);

    GB_set_sample_rate(&gb, sample_rate);
    GB_set_highpass_filter_mode(&gb, GB_HIGHPASS_ACCURATE);
    GB_apu_set_sample_callback(&gb, push_sample);
}

// GB_run_frame reports 0 because timing sync resets its counter WTH
EMSCRIPTEN_KEEPALIVE double gb_frame(void)
{
    uint64_t ticks = 0;
    double ticks_per_ms = TICKS_PER_CLOCK * GB_get_clock_rate(&gb) / 1000.0;

    sample_count = 0;
    vblank_occurred = false;
    while (!vblank_occurred) {
        ticks += GB_run(&gb);
    }
    return ticks / ticks_per_ms;
}

EMSCRIPTEN_KEEPALIVE void gb_keys(GB_key_mask_t mask)
{
    GB_set_key_mask(&gb, mask);
}

EMSCRIPTEN_KEEPALIVE uint32_t *gb_pixels(void)
{
    return pixels;
}

EMSCRIPTEN_KEEPALIVE GB_sample_t *gb_samples(void)
{
    return samples;
}

EMSCRIPTEN_KEEPALIVE unsigned gb_sample_count(void)
{
    return sample_count;
}
