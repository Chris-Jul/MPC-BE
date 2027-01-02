/*
 * Native CinemaOSD, adapted from the CinemaOSD v0.2 MPC-BE companion.
 * Distributed under the GNU General Public License, version 3 or later.
 */
#pragma once

#include "CinemaSettings.h"
#include <vector>
#include <string>
#include <climits>
#include <atomic>
#include <mutex>
#include <thread>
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
              IDSMChapterBag* chapters, const CinemaStyle& style, int preview, bool force = false);
    struct TrackChoice {
        UINT command;
        std::wstring name;
        bool active;
    };
    bool OpenTracks(const std::wstring& title, std::vector<TrackChoice> choices);
    void Toggle(bool chapters);
    bool ListOpen() const { return m_list || TracksOpen(); }
    std::wstring TrackName(UINT command) const;
    bool TracksOpen() const { return !m_tracks.empty(); }
    bool TrackMouse(UINT message, POINT point, UINT& command);
    bool Key(UINT key, bool repeat, REFERENCE_TIME& seekTarget, UINT& command);
    void Reset();
    // Refine MPC-BE geometry using FrankyRenderer's measured picture ratio.
    void RefinePicture(CRect& picture);

private:
    struct Chapter {
        REFERENCE_TIME start;
        std::wstring name;
    };

    // The control channel can take hundreds of milliseconds. Poll from a
    // worker with its own message-only reply window, never the player UI.
    std::thread m_ratioThread;
    HANDLE m_ratioWake = nullptr;
    std::atomic<bool> m_ratioStop{false};
    std::atomic<bool> m_ratioActive{false};
    std::atomic<ULONGLONG> m_ratioEpoch{1};
    std::mutex m_ratioMutex;
    ULONGLONG m_resultEpoch = 0;
    double m_pictureRatio = 0;
    void RatioWorker();
    void StopRatioWorker();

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
    CinemaStyle m_style;
    int m_preview = 0;
    ULONGLONG m_manualUntil = 0, m_pauseUntil = 0;
    BYTE m_alpha = 255, m_target = 255;
    static void CALLBACK FadeTimer(HWND wnd, UINT, UINT_PTR, DWORD);
    void FadeTo(BYTE target);
    std::wstring m_chosenLabel;
    UINT m_chosenCommand = 0;
    void ValidateTrack(int index, UINT& command);
    POINT m_mouse = { LONG_MIN, LONG_MIN };
    ULONGLONG m_mouseUntil = 0, m_tipUntil = 0, m_lastDraw = 0;
    CRect m_lastPicture;
    REFERENCE_TIME m_position = 0, m_duration = 0;
    std::vector<Chapter> m_chapters;
    int m_selected = 0;
    std::wstring m_tip;

    struct TrackHit { CRect rect; int index; };
    std::vector<TrackChoice> m_tracks;
    std::vector<TrackHit> m_trackHits;
    std::wstring m_trackTitle;
    CRect m_trackPanel{0, 0, 0, 0};
    int m_trackSelected = 0, m_trackPressed = -1;
    bool m_trackMouseDown = false;
    void CloseTracks();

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
