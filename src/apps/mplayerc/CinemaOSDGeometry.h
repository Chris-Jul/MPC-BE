/*
 * CinemaOSD: renderer status parsing and visible picture geometry.
 * Distributed under the GNU General Public License, version 3 or later.
 */
#pragma once

#include <algorithm>
#include <charconv>
#include <cmath>
#include <string_view>

namespace CinemaOSDGeometry {

// FrankyRenderer control protocol v1: ratio in [Control] is the movie
// picture without black bars. Ignore similarly named statistics fields.
inline double ReadPictureRatio(std::string_view status)
{
    bool control = false, playing = false;
    double ratio = 0;
    while (!status.empty()) {
        const auto end = status.find('\n');
        auto line = status.substr(0, end);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        if (!line.empty() && line.front() == '[') {
            control = line == "[Control]";
        } else if (control) {
            if (line == "state=running" || line == "state=paused") playing = true;
            if (line.substr(0, 6) == "ratio=") {
                const auto value = line.substr(6);
                double number = 0;
                if (!value.empty()) {
                    auto parsed = std::from_chars(value.data(), value.data() + value.size(), number);
                    if (parsed.ec == std::errc{} && parsed.ptr == value.data() + value.size() &&
                        number > 0.3 && number < 5.0) ratio = number;
                }
            }
        }
        if (end == std::string_view::npos) break;
        status.remove_prefix(end + 1);
    }
    return playing ? ratio : 0;
}

struct Rect {
    int left, top, right, bottom;
};

// As in CinemaOSD 0.2, fit the measured image into the target frame.
// Keep the original bounds if the ratio is unknown or differs only by
// measurement/rounding noise (e.g. 1.78 versus 16:9). Never expand outside
// the destination supplied by MPC-BE.
inline Rect FitPicture(Rect frame, double ratio)
{
    const int w = frame.right - frame.left, h = frame.bottom - frame.top;
    if (w <= 0 || h <= 0 || !(ratio > 0.3 && ratio < 5.0) ||
        std::abs(static_cast<double>(w) / h - ratio) <= 0.025) return frame;

    if (static_cast<double>(w) / h > ratio) {
        const int pw = (std::min)(w, (std::max)(1, static_cast<int>(std::lround(h * ratio))));
        frame.left += (w - pw) / 2;
        frame.right = frame.left + pw;
    } else {
        const int ph = (std::min)(h, (std::max)(1, static_cast<int>(std::lround(w / ratio))));
        frame.top += (h - ph) / 2;
        frame.bottom = frame.top + ph;
    }
    return frame;
}

// Layout in picture-local pixels. Keep the menu clear of the upper clocks
// and the lower timing labels, whatever the video aspect ratio.
struct TrackPanel {
    float x, y, width, height, row, header, footer, scale;
    int first, count;
};
inline TrackPanel LayoutTracks(int width, int height, int total, int selected)
{
    if (width <= 0 || height <= 0 || total <= 0) return {};
    const float w = static_cast<float>(width), h = static_cast<float>(height);
    const float u = (std::min)(w / 1920.0f, h / 770.0f);
    const float row = 56*u, header = 62*u, footer = 42*u;
    const float bottom = h - 147*u;
    const int count = (std::min)(total, (std::max)(1,
        static_cast<int>((bottom - 133*u - header - footer) / row)));
    const int first = std::clamp(selected - count / 2, 0, total - count);
    const float panelWidth = (std::min)(w * 0.68f, 1200*u);
    const float panelHeight = header + row * count + footer;
    return {w - w*.023f - panelWidth, bottom - panelHeight,
        panelWidth, panelHeight, row, header, footer, u, first, count};
}

} // namespace CinemaOSDGeometry
