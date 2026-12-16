#pragma once

namespace SpikeRadio
{
constexpr bool validModem(float bw, unsigned sf, unsigned cr)
{
    return (bw == 125 || bw == 250 || bw == 500) && sf >= 7 && sf <= 12 && cr >= 5 && cr <= 8;
}

constexpr bool inBand(float mhz, float bw)
{
    return mhz - bw / 2000 >= 433.0f && mhz + bw / 2000 <= 434.0f;
}

template <typename Radio, typename Wait> bool busy(Radio &radio, Wait wait)
{
    if (radio.startChannelScan() != RADIOLIB_ERR_NONE)
        return true;
    do {
        const auto flags = radio.readReg(RADIOLIB_SX127X_REG_IRQ_FLAGS);
        if (flags & RADIOLIB_SX127X_CLEAR_IRQ_FLAG_CAD_DONE)
            return (flags & RADIOLIB_SX127X_CLEAR_IRQ_FLAG_CAD_DETECTED) != 0;
    } while (wait());
    return true;
}
} // namespace SpikeRadio
