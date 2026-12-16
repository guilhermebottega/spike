#include <RadioLib.h>
#include "variant.h"
#include "SpikeRadio.h"
#include "SpikeFace.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>

#if !defined(USE_RF95) || !defined(USE_SSD1306) || defined(USE_SX1262) || !defined(BUTTON_NEED_PULLUP)
#error Invalid SPIKE hardware selection
#endif
static_assert(LORA_SCK == 18 && LORA_MISO == 19 && LORA_MOSI == 23 && LORA_CS == 5);
static_assert(LORA_RESET == 14 && LORA_DIO0 == 26 && LORA_DIO1 == RADIOLIB_NC && LORA_DIO2 == RADIOLIB_NC);
static_assert(I2C_SDA == 21 && I2C_SCL == 22 && HAS_SCREEN && !HAS_GPS);
static_assert(BUTTON_PIN == 0 && BUTTON_ACTIVE_LOW && BUTTON_ACTIVE_PULLUP);
static_assert(RF95_MAX_POWER == 5);
static_assert(SpikeRadio::validModem(250, 11, 5) && SpikeRadio::validModem(125, 12, 8));
static_assert(!SpikeRadio::validModem(0, 11, 5) && !SpikeRadio::validModem(125, 6, 5));
static_assert(!SpikeRadio::validModem(250, 11, 9) && !SpikeRadio::validModem(1000, 11, 5));
static_assert(SpikeRadio::inBand(433.125f, 250) && SpikeRadio::inBand(433.875f, 250));
static_assert(!SpikeRadio::inBand(433.125f, 500) && !SpikeRadio::inBand(433.876f, 250));
static_assert(!SpikeRadio::inBand(915, 125) && !SpikeRadio::inBand(868, 125) && !SpikeRadio::inBand(NAN, 125));

struct Scan {
    int result, flags, reads = 0;
    int startChannelScan() { return result; }
    int readReg(int address)
    {
        assert(address == 0x12);
        return ++reads == 1 ? 0 : flags;
    }
};

struct Panel {
    std::array<unsigned char, 128 * 64> pixels{};
    void fillRect(int x, int y, int w, int h)
    {
        assert(x >= 0 && y >= 0 && w > 0 && h > 0 && x + w <= 128 && y + h <= 64);
        for (int row = y; row < y + h; ++row)
            for (int col = x; col < x + w; ++col)
                pixels[row * 128 + col] = 255;
    }
};

int main(int argc, char **)
{
    static_assert(SpikeFace::frame(119999, 120000) == -1 && SpikeFace::frame(120000, 120000) == SpikeFace::idle);
    static_assert(SpikeFace::frame(500, 1000) == -1 && SpikeFace::frame(0, 120000) == -1);
    Panel first, previous;
    int changes = 0;
    for (int i = 0; i <= SpikeFace::idle + SpikeFace::cycle; ++i) {
        Panel panel;
        const int phase = SpikeFace::frame(120000 + i * SpikeFace::frameMs, 120000);
        assert(phase == (i == SpikeFace::idle + SpikeFace::cycle ? SpikeFace::idle : i));
        SpikeFace::draw(panel, phase);
        assert(panel.pixels != Panel{}.pixels);
        for (int y = 0; y < 64; ++y)
            for (int x = 0; x < 11; ++x)
                assert(!panel.pixels[y * 128 + x] && !panel.pixels[y * 128 + 127 - x]);
        if (i == SpikeFace::idle)
            first = panel;
        if (i > SpikeFace::idle && panel.pixels != previous.pixels)
            ++changes;
        previous = panel;
        if (argc > 1 && i < SpikeFace::cycle)
            fwrite(panel.pixels.data(), 1, panel.pixels.size(), stdout);
    }
    assert(previous.pixels == first.pixels && changes >= SpikeFace::cycle / 2);
    if (argc > 1)
        return 0;
    printf("PASS SPIKE: continuous visor, %d changes per cycle, 128x64 bounds, timeout\n", changes);
    Scan clear{0, 4}, detected{0, 5}, timeout{0, 0}, failure{-1, 4};
    int attempts = 0;
    auto wait = [&]() { return ++attempts < 5; };
    assert(!SpikeRadio::busy(clear, wait) && clear.reads == 2);
    assert(SpikeRadio::busy(detected, wait) && detected.reads == 2);
    assert(SpikeRadio::busy(failure, wait) && failure.reads == 0);
    assert(SpikeRadio::busy(timeout, wait) && timeout.reads == 3);
    puts("PASS SPIKE: pins, RF limits, CAD clear/detected/error/timeout");
}
