/*
 * Native CinemaOSD, adapted from the CinemaOSD v0.2 MPC-BE companion.
 * Distributed under the GNU General Public License, version 3 or later.
 */
#pragma once

#include <vector>
#include <string>
#include <climits>
#include "DSUtil/DSMPropertyBag.h"

// Owned by CMainFrame; all calls are made on the player UI thread.
// Coordinates are physical screen pixels of the visible video, not the player window.
class CCinemaOSD final
{
public:
    CCinemaOSD() = default;
    ~CCinemaOSD();
    CCinemaOSD(const CCinemaOSD&) = delete;
    CCinemaOSD& operator=(const CCinemaOSD&) = delete;

    void Tick(HWND owner, const CRect& picture, const CRect& viewport,
              bool paused, REFERENCE_TIME position, REFERENCE_TIME duration,
              IDSMChapterBag* chapters, bool force = false);
    bool Key(UINT key, bool repeat, REFERENCE_TIME& seekTarget);
    void Reset();

private:
    struct Chapter {
        REFERENCE_TIME start;
        std::wstring name;
    };

    HWND m_window = nullptr;
    HDC m_dc = nullptr;
    HBITMAP m_bitmap = nullptr;
    HGDIOBJ m_oldBitmap = nullptr;
    void* m_bits = nullptr;
    ULONG_PTR m_gdiToken = 0;
    int m_width = 0, m_height = 0;
    bool m_manual = false, m_list = false, m_pauseHidden = false;
    bool m_paused = false, m_mouseIn = false, m_dirty = true;
    bool m_visible = false;
    POINT m_mouse = { LONG_MIN, LONG_MIN };
    ULONGLONG m_mouseUntil = 0, m_tipUntil = 0, m_lastDraw = 0;
    CRect m_lastPicture;
    REFERENCE_TIME m_position = 0, m_duration = 0;
    std::vector<Chapter> m_chapters;
    int m_selected = 0;
    std::wstring m_tip;

    int Current() const;
    bool WantsDisplay(ULONGLONG now) const;
    void Dismiss();
    void Hide();
    void FreeSurface();
    bool EnsureSurface(int width, int height);
    bool EnsureWindow(HWND owner);
    void ReadChapters(IDSMChapterBag* chapters);
    void Draw(HWND owner, const CRect& picture);
};
