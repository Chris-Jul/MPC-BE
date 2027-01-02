// CinemaOSD 0.4 - GPL-3.0-or-later
#pragma once
#include <algorithm>

// Private command IDs, outside the dynamic menu ranges.
constexpr unsigned short CinemaToggleId = 11990;
constexpr unsigned short CinemaChaptersId = 11991;

struct CinemaStyle {
    int mouse = 0, pause = 0, seconds = 0, fade = 0, window = 0;
    int notifications = 1, placement = 0;
    int clock = 1, end = 1, elapsed = 1, duration = 1, remaining = 1;
    int chapter = 1, markers = 1;
    int times = 100, bar = 100, chapters = 100, audio = 80, subs = 80;
    int opacity = 90, outline = 100, horizontal = 23, vertical = 40;
    int accent = 0x41b2ff; // COLORREF
    int simplify = 1, details = 1, rows = 0, close = 1;
};

struct CinemaField {
    const wchar_t* key;
    int CinemaStyle::*member;
    int low, high;
};

inline constexpr CinemaField CinemaFields[] = {
    {L"Mouse", &CinemaStyle::mouse, 0, 1},
    {L"Pause", &CinemaStyle::pause, 0, 1},
    {L"Seconds", &CinemaStyle::seconds, 0, 60},
    {L"Fade", &CinemaStyle::fade, 0, 1},
    {L"Window", &CinemaStyle::window, 0, 1},
    {L"TrackNotifications", &CinemaStyle::notifications, 0, 1},
    {L"Position", &CinemaStyle::placement, 0, 4},
    {L"Clock", &CinemaStyle::clock, 0, 1},
    {L"End", &CinemaStyle::end, 0, 1},
    {L"Elapsed", &CinemaStyle::elapsed, 0, 1},
    {L"Duration", &CinemaStyle::duration, 0, 1},
    {L"Remaining", &CinemaStyle::remaining, 0, 1},
    {L"Chapter", &CinemaStyle::chapter, 0, 1},
    {L"Markers", &CinemaStyle::markers, 0, 1},
    {L"Times", &CinemaStyle::times, 50, 150},
    {L"Bar", &CinemaStyle::bar, 50, 150},
    {L"Chapters", &CinemaStyle::chapters, 50, 150},
    {L"Audio", &CinemaStyle::audio, 50, 150},
    {L"Subtitles", &CinemaStyle::subs, 50, 150},
    {L"Opacity", &CinemaStyle::opacity, 0, 100},
    {L"Outline", &CinemaStyle::outline, 0, 200},
    {L"Horizontal", &CinemaStyle::horizontal, 0, 100},
    {L"Vertical", &CinemaStyle::vertical, 20, 100},
    {L"Accent", &CinemaStyle::accent, 0, 0xffffff},
    {L"Simplify", &CinemaStyle::simplify, 0, 1},
    {L"Details", &CinemaStyle::details, 0, 1},
    {L"Rows", &CinemaStyle::rows, 0, 24},
    {L"Close", &CinemaStyle::close, 0, 1}
};

struct CinemaSettings {
    int active = 0;
    CinemaStyle profiles[2];
    CinemaSettings() { Reset(1); }
    void Reset(int i) {
        profiles[i] = CinemaStyle{};
        if (i == 1) {
            profiles[i].times = profiles[i].chapters = 80;
            profiles[i].opacity = 85;
        }
    }
    const CinemaStyle& Current() const { return profiles[active]; }
    template<class Profile> void Transfer(Profile& profile, bool save) {
        if (save) profile.WriteInt(L"CinemaOSD", L"Profile", active);
        else {
            *this = CinemaSettings{};
            profile.ReadInt(L"CinemaOSD", L"Profile", active, 0, 1);
            active = std::clamp(active, 0, 1);
        }
        for (int i = 0; i < 2; ++i) {
            const auto section = i ? L"CinemaOSD.Monitor" : L"CinemaOSD.Cinema";
            for (const auto& field : CinemaFields) {
                auto& value = profiles[i].*field.member;
                if (save) profile.WriteInt(section, field.key, value);
                else {
                    profile.ReadInt(section, field.key, value, field.low, field.high);
                    value = std::clamp(value, field.low, field.high);
                }
            }
        }
    }
};
