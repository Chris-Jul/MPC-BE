/*
 * CinemaOSD: renderer status parsing and visible picture geometry.
 * Distributed under the GNU General Public License, version 3 or later.
 */
#pragma once

#include "CinemaSettings.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <string_view>
#include <string>
#include <regex>
#include <cwctype>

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

// Display only: never change the menu command or splitter metadata.
inline std::wstring CompactTrackLabel(const std::wstring& original)
{
    static const std::wregex flags(LR"(\s*\[\s*(?:default|forced)(?:\s*,\s*(?:default|forced))*\s*\])",
                                  std::regex_constants::icase);
    auto trim = [](std::wstring value) {
        while (!value.empty() && std::iswspace(value.front())) value.erase(0, 1);
        while (!value.empty() && std::iswspace(value.back())) value.pop_back();
        return value;
    };
    auto label = trim(std::regex_replace(original, flags, L""));
    const auto comma = label.find(L',');
    if (comma != std::wstring::npos) {
        const auto first = trim(label.substr(0, comma));
        const auto second = trim(label.substr(comma + 1));
        if (!first.empty() && second.size() >= first.size() &&
            std::equal(first.begin(), first.end(), second.begin(),
                [](wchar_t a, wchar_t b) { return std::towlower(a) == std::towlower(b); }) &&
            (second.size() == first.size() || std::iswspace(second[first.size()]) ||
             second[first.size()] == L'(')) {
            label = second;
        }
    }
    return label.empty() ? original : label;
}

inline std::wstring TrackLabel(const std::wstring& original, bool audio, const CinemaStyle& style)
{
    auto text = style.simplify ? CompactTrackLabel(original) : original;
    if (audio && !style.details && !text.empty() && text.back() == L')') {
        // Only strip a final technical suffix. Keep e.g. "(Audio 2)" or "(Commentary)".
        const auto start = text.rfind(L" (");
        if (start != std::wstring::npos && start > 0) {
            const auto tail = text.substr(start);
            static const std::wregex technical(
                LR"((\b(?:k?Hz|chn|channels?|k?bit/s|kbps|Mbps|DTS|AC-?3|Atmos|TrueHD|Dolby|AAC|FLAC|PCM|Opus|Vorbis|MP3)\b))",
                std::regex_constants::icase);
            if (std::regex_search(tail, technical)) text.resize(start);
        }
    }
    return text;
}

struct Metrics {
    float u, side, top, bottom, timeUnit, barUnit, timeY, barY;
};
inline Metrics Measure(float w, float h, const CinemaStyle& style)
{
    const float u = (std::min)(w/1920.f, h/770.f);
    const float side = (std::max)(6*u, w*style.horizontal/1000.f);
    const float t = u*style.times/100.f, b = u*style.bar/100.f;
    const float y = h-(std::max)(style.vertical*u, 15*b);
    const float timeY = y - 18*b - 26*t;
    const float top = style.vertical*u + 93*t;
    return {u,side,top,timeY-63*t,t,b,timeY,y};
}

struct TrackPanel {
    float x, y, width, height, row, header, footer, scale;
    int first, count;
};
inline TrackPanel LayoutTracks(int width, int height, int total, int selected,
                               float desiredWidth = 0, const CinemaStyle& style = {},
                               bool subtitles = false)
{
    if (width <= 0 || height <= 0 || total <= 0) return {};
    const float w = static_cast<float>(width), h = static_cast<float>(height);
    const auto m = Measure(w,h,style);
    const float scale = m.u * (subtitles ? style.subs : style.audio) / 80.f;
    const float u = (std::min)(scale, (m.bottom-m.top)/120.f);
    const float row = 42*u, header = 46*u, footer = 32*u;
    const int limit = style.rows ? (std::min)(style.rows,total) : total;
    const int count = (std::min)(limit, (std::max)(1,
        static_cast<int>((m.bottom-m.top-header-footer)/row)));
    const int first = std::clamp(selected-count/2,0,total-count);
    const float maxWidth = (std::min)(w*.68f,1200*m.u);
    const float panelWidth = desiredWidth > 0 ?
        (std::min)(maxWidth,(std::max)(240*u,desiredWidth)) : maxWidth;
    const float panelHeight = header + row * count + footer;
    return {w-m.side-panelWidth,m.bottom-panelHeight,panelWidth,panelHeight,
            row,header,footer,u,first,count};
}

} // namespace CinemaOSDGeometry
