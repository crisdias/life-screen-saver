#pragma once

#include <algorithm>
#include <random>
#include <string_view>

namespace life {

template <class Put>
void seedOmarchy(int w, int h, std::mt19937& rng, Put put) {
    if (w <= 0 || h <= 0) {
        return;
    }

    // Rasterized from Omarchy's installed logo.svg on its native 15-pixel grid.
    // The compact version was resampled letter by letter to preserve the gaps.
    // Digits assign alternating colors to complete letters.
    static constexpr std::string_view full[] = {
        ".................111.............................................................",
        "..00000......11111111111......0000000....1111111....0000000....1...1......0...0..",
        ".0000000....1111111111111....00000000...11111111...00000000...11...11....00...00.",
        "000...000..111...111...111..000...000..111...111..000...000..111...111..000...000",
        "000...000..111...111...111..000...000..111...111..000...000..111...111..000...000",
        "000...000..111...111...111..000...000..111...111..000...00...111...111..000...000",
        "000...000..111...111...111..000...000..111...111..000...0....111...111..000...000",
        "000...000..111...111...111..000...000..111...111..000........111...111..000...000",
        "000...000..111...111...111.0000000000.111111111...000.......11111111111.000000000",
        "000...000..111...111...111.0000000000.11111111....000......11111111111..000000000",
        "000...000..111...111...111..000...000..111........000........111...111........000",
        "000...000..111...111...111..000...000.1111111111..000...0....111...111...00...000",
        "000...000..111...111...111..000...000.1111111111..000...00...111...111..000...000",
        "000...000..111...111...111..000...000..111...111..000...000..111...111..000...000",
        "000...000..111...111...111..000...000..111...111..000...000..111...111..000...000",
        ".0000000....11...111...11...000...00...111...111..00000000...111...11....0000000.",
        "..00000......1...111...1....000...0....111...111..0000000....111...1......00000..",
        ".......................................111...11..................................",
        ".......................................111...1...................................",
    };
    static constexpr std::string_view compact[] = {
        "...........11...........................................",
        ".0000...11111111....00000...11111..00000...1..1....0..0.",
        "00..00.11..11..11..00..00..11..11.00..00..11..1...00..00",
        "00..00.11..11..11..00..00..11..11.00..00..11..1...00..00",
        "00..00.11..11..11..00..00..11..11.00..0...11..1...00..00",
        "00..00.11..11..11..000000..111111.00......111111..000000",
        "00..00.11..11..11..000000..11111..00.....1111111..000000",
        "00..00.11..11..11..00..00..111....00......11..1.......00",
        "00..00.11..11..11..00..00..111111.00..0...11..1...00..00",
        "00..00.11..11..11..00..00..11..11.00..00..11..1...00..00",
        "000000.11..11..11..00..00..11..11.00000...11..1...00000.",
        "..00.......11.......0......11..11.0000....11.......000..",
        "...........................11..1........................",
    };

    constexpr int compactWidth = static_cast<int>(compact[0].size());
    constexpr int fullWidth = static_cast<int>(full[0].size());
    constexpr int fullHeight = sizeof(full) / sizeof(full[0]);

    const int widthLimit = std::max(std::min(w, compactWidth), w - w / 7);
    const int heightLimit = h - h / 4;
    const bool useFull = widthLimit >= fullWidth && heightLimit >= fullHeight;
    const auto* bitmap = useFull ? full : compact;
    const int sourceWidth = static_cast<int>(bitmap[0].size());
    const int sourceHeight = useFull ? fullHeight : sizeof(compact) / sizeof(compact[0]);

    const int width = static_cast<int>(std::min<long long>(
        widthLimit, 1LL * heightLimit * sourceWidth / sourceHeight));
    const int height = std::max(1, static_cast<int>(
        (1LL * width * sourceHeight + sourceWidth / 2) / sourceWidth));
    const int left = (w - width) / 2;
    const int top = (h - height) / 2;
    const int firstTeam = std::uniform_int_distribution<int>(0, 1)(rng);
    bool planted = false;
    for (int y = 0; y < height; ++y) {
        const auto row = bitmap[(2LL * y + 1) * sourceHeight / (2LL * height)];
        for (int x = 0; x < width; ++x) {
            const char cell = row[(2LL * x + 1) * sourceWidth / (2LL * width)];
            if (cell != '.') {
                put(left + x, top + y, (cell - '0') ^ firstTeam);
                planted = true;
            }
        }
    }
    if (!planted) {
        put(w / 2, h / 2, firstTeam);
    }
}

} // namespace life
