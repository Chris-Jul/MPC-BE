/*
 * Native CinemaOSD, adapted from the CinemaOSD v0.2 MPC-BE companion.
 * Distributed under the GNU General Public License, version 3 or later.
 */
#include "stdafx.h"
#include "CinemaOSD.h"
#include "CinemaOSDGeometry.h"
#include <gdiplus.h>
#include <ctime>
#include <cwctype>
#include <limits>
#include <regex>

#pragma comment(lib, "gdiplus.lib")

namespace {
using namespace Gdiplus;
constexpr REFERENCE_TIME TicksPerSecond = 10000000;
const Color Gold(255, 255, 178, 65), Blue(255, 19, 163, 223);
const Color Pale(255, 236, 239, 244), Shade(195, 0, 0, 0);
const Color Grey(194, 130, 142, 155);

std::wstring TimeText(REFERENCE_TIME value)
{
    if (value < 0) return L"\u2212\u2212:\u2212\u2212:\u2212\u2212";
    const auto t = value / TicksPerSecond;
    wchar_t buffer[32] = {};
    swprintf_s(buffer, L"%02lld:%02lld:%02lld",
               static_cast<long long>(t / 3600),
               static_cast<long long>(t / 60 % 60),
               static_cast<long long>(t % 60));
    return buffer;
}

std::wstring ClockText(time_t t)
{
    tm local = {};
    wchar_t buffer[16] = {};
    if (localtime_s(&local, &t) != 0 ||
        !wcsftime(buffer, _countof(buffer), L"%H:%M", &local))
        return L"\u2212\u2212:\u2212\u2212";
    return buffer;
}

std::wstring Normalize(std::wstring text)
{
    std::wstring result;
    bool space = false;
    for (wchar_t ch : text) {
        if (iswspace(ch)) {
            space = !result.empty();
        } else {
            if (space) result += L' ';
            result += ch;
            space = false;
        }
    }
    return result;
}

std::wstring ChapterLabel(const std::wstring& name, int index)
{
    wchar_t number[24] = {};
    swprintf_s(number, L"%02d", index + 1);
    if (name.empty()) return std::wstring(L"Chapitre ") + number;
    static const std::wregex prefix(LR"(^(\d+\s*[.\-:)]|chap(itre|ter)?\s+\d+))",
                                    std::regex_constants::icase);
    if (std::regex_search(name, prefix)) return name;
    return std::wstring(number) + L". " + name;
}

void TrimOne(std::wstring& text)
{
    if (text.empty()) return;
    const auto last = text.back();
    text.pop_back();
    if (last >= 0xDC00 && last <= 0xDFFF &&
        !text.empty() && text.back() >= 0xD800 && text.back() <= 0xDBFF)
        text.pop_back();
}

void Fill(Graphics& g, Color color, REAL x, REAL y, REAL w, REAL h)
{
    if (w <= 0 || h <= 0) return;
    SolidBrush fill(color);
    g.FillRectangle(&fill, x, y, w, h);
}

void RectStroke(Graphics& g, Color color, REAL x, REAL y, REAL w, REAL h,
                REAL stroke)
{
    if (w <= 0 || h <= 0) return;
    Fill(g, color, x, y, w, h);
    Pen outline(Shade, stroke);
    g.DrawRectangle(&outline, x, y, w, h);
}

// Use outlined glyphs like the reference WPF panel, with a single-line fit.
void PutText(Graphics& g, std::wstring text, REAL x, REAL cy, REAL size,
             REAL maxWidth, bool center, bool bold, Color color)
{
    if (text.empty() || maxWidth < 1 || size <= 0) return;
    if (text.size() > 240) {
        while (text.size() > 239) TrimOne(text);
        text += L'\u2026';
    }

    FontFamily regular(L"Segoe UI");
    FontFamily semibold(L"Segoe UI Semibold");
    const FontFamily* family = bold && semibold.IsAvailable() ? &semibold : &regular;
    const int style = bold && family == &regular ? FontStyleBold : FontStyleRegular;
    if (!family->IsAvailable()) family = FontFamily::GenericSansSerif();
    StringFormat format(StringFormat::GenericTypographic());
    format.SetFormatFlags(StringFormatFlagsNoWrap | StringFormatFlagsNoClip);
    GraphicsPath path;
    RectF bounds;
    auto build = [&](const std::wstring& value, REAL fontSize) {
        path.Reset();
        path.AddString(value.c_str(), static_cast<INT>(value.size()), family,
                       style, fontSize, PointF(0, 0), &format);
        path.GetBounds(&bounds);
    };
    build(text, size);
    const REAL outlineWidth = (std::max)(1.3f, size * 0.122f);
    const REAL available = (std::max)(1.0f, maxWidth - outlineWidth);
    REAL fitted = size;
    if (bounds.Width > available) {
        fitted = (std::max)(size * 0.78f, size * available / bounds.Width);
        build(text, fitted);
    }
    if (bounds.Width > available) {
        while (!text.empty()) {
            TrimOne(text);
            build(text + L"\u2026", fitted);
            if (bounds.Width <= available) break;
        }
        if (bounds.Width > available) return;
    }
    Matrix move;
    move.Translate(x - bounds.X - (center ? bounds.Width / 2 : 0),
                   cy - bounds.Y - bounds.Height / 2);
    path.Transform(&move);
    Pen shadow(Shade, outlineWidth);
    shadow.SetLineJoin(LineJoinRound);
    SolidBrush ink(color);
    g.DrawPath(&shadow, &path);
    g.FillPath(&ink, &path);
}

// Match PutText's outlined glyph measurement so the panel fits actual text.
REAL TrackTextWidth(const std::wstring& value, REAL size, bool bold)
{
    std::wstring text = value;
    if (text.empty()) return 0;
    if (text.size() > 240) {
        while (text.size() > 239) TrimOne(text);
        text += L'\u2026';
    }
    FontFamily regular(L"Segoe UI"), semibold(L"Segoe UI Semibold");
    const FontFamily* family = bold && semibold.IsAvailable() ? &semibold : &regular;
    const int style = bold && family == &regular ? FontStyleBold : FontStyleRegular;
    if (!family->IsAvailable()) family = FontFamily::GenericSansSerif();
    StringFormat format(StringFormat::GenericTypographic());
    format.SetFormatFlags(StringFormatFlagsNoWrap | StringFormatFlagsNoClip);
    GraphicsPath path;
    RectF bounds;
    path.AddString(text.c_str(), static_cast<INT>(text.size()), family,
                   style, size, PointF(0, 0), &format);
    if (path.GetBounds(&bounds) != Ok) return 0;
    return bounds.Width + (std::max)(1.3f, size * 0.122f);
}

void Pair(Graphics& g, const wchar_t* label, const std::wstring& value,
          REAL x, REAL y, REAL u, REAL width)
{
    PutText(g, label, x, y - 31*u, 19*u, width, true, false, Gold);
    PutText(g, value, x, y, 30*u, width, true, true, Gold);
}

LRESULT CALLBACK OverlayProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_NCHITTEST) return HTTRANSPARENT;
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (msg == WM_ERASEBKGND) return TRUE;
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}
// FrankyRenderer's documented same-process status protocol. A dedicated
// reply HWND avoids interfering with MPC-BE's own WM_COPYDATA slave API.
HWND FindFrankyControl()
{
    const auto pid = ::GetCurrentProcessId();
    const auto title = std::to_wstring(pid);
    HWND channel = ::FindWindowExW(HWND_MESSAGE, nullptr,
                                   L"FrankyRendererControl", title.c_str());
    DWORD peer = 0;
    if (channel) ::GetWindowThreadProcessId(channel, &peer);
    return peer == pid ? channel : nullptr;
}

struct RatioReply {
    HWND channel = nullptr;
    ULONG_PTR serial = 0;
    bool received = false;
    double ratio = 0;
};

LRESULT CALLBACK RatioReplyProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_NCCREATE) {
        auto* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        ::SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                            reinterpret_cast<LONG_PTR>(create->lpCreateParams));
    } else if (msg == WM_COPYDATA) {
        auto* reply = reinterpret_cast<RatioReply*>(
            ::GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        const auto* data = reinterpret_cast<const COPYDATASTRUCT*>(lParam);
        if (!reply || !reply->channel || reply->channel != reinterpret_cast<HWND>(wParam) ||
            !data || data->dwData != reply->serial || !data->lpData ||
            data->cbData == 0 || data->cbData > 512 * 1024) return FALSE;
        std::string_view status(static_cast<const char*>(data->lpData), data->cbData);
        while (!status.empty() && status.back() == '\0') status.remove_suffix(1);
        reply->ratio = CinemaOSDGeometry::ReadPictureRatio(status);
        reply->received = true;
        return TRUE;
    }
    return ::DefWindowProcW(hwnd, msg, wParam, lParam);
}
} // namespace

CCinemaOSD::~CCinemaOSD()
{
    Reset();
    StopRatioWorker();
    if (m_window && ::IsWindow(m_window)) ::DestroyWindow(m_window);
    FreeSurface();
    if (m_gdiToken) Gdiplus::GdiplusShutdown(m_gdiToken);
}

void CCinemaOSD::RefinePicture(CRect& picture)
{
    // Do not start a worker when a different video renderer is in use.
    if (!m_ratioThread.joinable()) {
        if (!FindFrankyControl()) return;
        m_ratioWake = ::CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!m_ratioWake) return;
        try {
            m_ratioThread = std::thread([this] { RatioWorker(); });
        } catch (...) {
            ::CloseHandle(m_ratioWake);
            m_ratioWake = nullptr;
            return;
        }
    }
    if (!m_ratioActive.exchange(true)) ::SetEvent(m_ratioWake);

    double ratio = 0;
    {
        std::lock_guard<std::mutex> lock(m_ratioMutex);
        if (m_resultEpoch == m_ratioEpoch.load()) ratio = m_pictureRatio;
    }
    const auto fitted = CinemaOSDGeometry::FitPicture(
        {static_cast<int>(picture.left), static_cast<int>(picture.top),
         static_cast<int>(picture.right), static_cast<int>(picture.bottom)}, ratio);
    picture.SetRect(fitted.left, fitted.top, fitted.right, fitted.bottom);
}

void CCinemaOSD::RatioWorker()
{
    RatioReply reply;
    const HINSTANCE instance = ::GetModuleHandleW(nullptr);
    const wchar_t className[] = L"MPCBE_CinemaOSDRatioReply";
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.hInstance = instance;
    wc.lpfnWndProc = RatioReplyProc;
    wc.lpszClassName = className;
    if (!::RegisterClassExW(&wc) && ::GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return;

    HWND receiver = ::CreateWindowExW(0, className, L"", 0, 0, 0, 0, 0,
        HWND_MESSAGE, nullptr, instance, &reply);
    if (!receiver) return;

    while (!m_ratioStop.load()) {
        if (m_ratioActive.load()) {
            const auto epoch = m_ratioEpoch.load();
            reply.channel = FindFrankyControl();
            reply.received = false;
            reply.ratio = 0;
            if (reply.channel) {
                ++reply.serial;
                // status is read-only. FrankyRenderer sends the response
                // synchronously back to receiver. Do NOT use SMTO_BLOCK,
                // or the reply cannot be dispatched on this thread.
                char request[] = "status";
                COPYDATASTRUCT data = {reply.serial, static_cast<DWORD>(sizeof(request) - 1), request};
                DWORD_PTR result = 0;
                const auto sent = ::SendMessageTimeoutW(reply.channel, WM_COPYDATA,
                    reinterpret_cast<WPARAM>(receiver), reinterpret_cast<LPARAM>(&data),
                    SMTO_ABORTIFHUNG | SMTO_ERRORONEXIT, 750, &result);
                if (sent && reply.received && reply.ratio > 0) {
                    std::lock_guard<std::mutex> lock(m_ratioMutex);
                    // An old file's reply must not outlive Reset().
                    if (m_ratioActive.load() && m_ratioEpoch.load() == epoch) {
                        if (m_resultEpoch != epoch ||
                            std::abs(m_pictureRatio - reply.ratio) > 0.025) {
                            m_pictureRatio = reply.ratio;
                            m_resultEpoch = epoch;
                        }
                    }
                }
            } else {
                std::lock_guard<std::mutex> lock(m_ratioMutex);
                if (m_ratioEpoch.load() == epoch) {
                    m_pictureRatio = 0;
                    m_resultEpoch = epoch;
                }
            }
            reply.channel = nullptr;
        }

        // Dispatch sent/posted messages even between polls, including any
        // reply which arrived after a timeout. Such stale replies are ignored.
        const auto deadline = ::GetTickCount64() + 450;
        while (!m_ratioStop.load()) {
            const auto now = ::GetTickCount64();
            if (now >= deadline) break;
            const auto wait = ::MsgWaitForMultipleObjectsEx(1, &m_ratioWake,
                static_cast<DWORD>(deadline - now), QS_ALLINPUT, MWMO_INPUTAVAILABLE);
            if (wait == WAIT_OBJECT_0 || wait == WAIT_TIMEOUT || wait == WAIT_FAILED) break;
            MSG msg = {};
            while (::PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
                if (msg.message != WM_QUIT) ::DispatchMessageW(&msg);
            }
        }
    }
    ::DestroyWindow(receiver);
}

void CCinemaOSD::StopRatioWorker()
{
    m_ratioStop.store(true);
    if (m_ratioWake) ::SetEvent(m_ratioWake);
    if (m_ratioThread.joinable()) m_ratioThread.join();
    if (m_ratioWake) ::CloseHandle(m_ratioWake);
    m_ratioWake = nullptr;
}

void CCinemaOSD::Hide()
{
    if (m_window && ::IsWindow(m_window) && m_visible)
        ::ShowWindow(m_window, SW_HIDE);
    m_visible = false;
}

void CCinemaOSD::Reset()
{
    // Invalidate pending measurements on stop, change of file or loss of
    // the playback context. Reset never waits on the renderer.
    if (m_ratioActive.exchange(false)) {
        m_ratioEpoch.fetch_add(1);
    }
    Hide();
    m_manual = m_list = m_pauseHidden = m_paused = m_mouseIn = false;
    m_mouseUntil = m_tipUntil = m_lastDraw = 0;
    m_mouse = { LONG_MIN, LONG_MIN };
    m_chapters.clear();
    CloseTracks();
    m_tip.clear();
    m_selected = 0;
    m_lastPicture.SetRectEmpty();
    m_dirty = true;
}

void CCinemaOSD::Dismiss()
{
    m_manual = m_list = false;
    CloseTracks();
    m_pauseHidden = true;
    m_mouseUntil = m_tipUntil = 0;
    m_tip.clear();
    m_dirty = true;
    Hide();
}

void CCinemaOSD::FreeSurface()
{
    if (m_dc && m_oldBitmap) ::SelectObject(m_dc, m_oldBitmap);
    if (m_bitmap) ::DeleteObject(m_bitmap);
    if (m_dc) ::DeleteDC(m_dc);
    m_dc = nullptr;
    m_bitmap = nullptr;
    m_oldBitmap = nullptr;
    m_bits = nullptr;
    m_width = m_height = 0;
}

bool CCinemaOSD::EnsureSurface(int w, int h)
{
    if (m_dc && m_bits && w == m_width && h == m_height) return true;
    FreeSurface();
    if (w < 120 || h < 80 || w > 16384 || h > 16384 ||
        static_cast<unsigned long long>(w) * h > 90000000ULL) return false;
    BITMAPINFO info = {};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = w;
    info.bmiHeader.biHeight = -h;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    m_dc = ::CreateCompatibleDC(nullptr);
    if (!m_dc) return false;
    m_bitmap = ::CreateDIBSection(m_dc, &info, DIB_RGB_COLORS, &m_bits, nullptr, 0);
    if (!m_bitmap || !m_bits) { FreeSurface(); return false; }
    m_oldBitmap = ::SelectObject(m_dc, m_bitmap);
    if (!m_oldBitmap || m_oldBitmap == HGDI_ERROR) {
        m_oldBitmap = nullptr;
        FreeSurface();
        return false;
    }
    m_width = w; m_height = h;
    return true;
}

bool CCinemaOSD::EnsureWindow(HWND owner)
{
    if (m_window && ::IsWindow(m_window)) return true;
    m_window = nullptr;
    if (!m_gdiToken) {
        Gdiplus::GdiplusStartupInput input;
        if (Gdiplus::GdiplusStartup(&m_gdiToken, &input, nullptr) != Gdiplus::Ok) {
            m_gdiToken = 0;
            return false;
        }
    }
    static const wchar_t className[] = L"MPCBE_CinemaOSD02";
    const HINSTANCE instance = ::GetModuleHandleW(nullptr);
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.hInstance = instance;
    wc.lpfnWndProc = OverlayProc;
    wc.lpszClassName = className;
    if (!::RegisterClassExW(&wc) && ::GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return false;
    m_window = ::CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT |
        WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, className, L"CinemaOSD",
        WS_POPUP, 0, 0, 0, 0, owner, nullptr, instance, nullptr);
    return m_window != nullptr;
}

int CCinemaOSD::Current() const
{
    int result = -1;
    for (int i = 0; i < static_cast<int>(m_chapters.size()); ++i) {
        if (m_chapters[i].start > m_position) break;
        result = i;
    }
    return result;
}

void CCinemaOSD::ReadChapters(IDSMChapterBag* chapters)
{
    std::vector<Chapter> result;
    if (chapters) {
        const auto count = chapters->ChapGetCount();
        for (DWORD i = 0; i < count; ++i) {
            CComBSTR name;
            REFERENCE_TIME start = 0;
            if (SUCCEEDED(chapters->ChapGet(i, &start, &name)) && start >= 0) {
                result.push_back({start, Normalize(name.m_str ?
                    std::wstring(name.m_str, name.Length()) : std::wstring())});
            }
        }
        std::stable_sort(result.begin(), result.end(),
            [](const Chapter& a, const Chapter& b) { return a.start < b.start; });
    }
    m_chapters.swap(result);
    if (m_chapters.empty()) {
        m_selected = 0;
        m_list = false;
    } else {
        m_selected = std::clamp(m_selected, 0, static_cast<int>(m_chapters.size()) - 1);
    }
}

bool CCinemaOSD::WantsDisplay(ULONGLONG now) const
{
    return m_manual || m_list || TracksOpen() || (m_paused && !m_pauseHidden) ||
        now < m_mouseUntil || now < m_tipUntil;
}

void CCinemaOSD::CloseTracks()
{
    m_tracks.clear();
    m_trackHits.clear();
    m_trackTitle.clear();
    m_trackPanel.SetRectEmpty();
    m_trackSelected = 0;
    m_trackPressed = -1;
    m_trackMouseDown = false;
}

bool CCinemaOSD::OpenTracks(const std::wstring& title, std::vector<TrackChoice> choices)
{
    if (choices.empty()) return false;
    if (TracksOpen() && m_trackTitle == title) {
        Dismiss();
        return true;
    }
    CloseTracks();
    m_trackTitle = title;
    for (auto& choice : choices)
        choice.name = CinemaOSDGeometry::CompactTrackLabel(Normalize(choice.name));
    m_tracks.swap(choices);
    for (int i = 0; i < static_cast<int>(m_tracks.size()); ++i) {
        if (m_tracks[i].active) {
            m_trackSelected = i;
            break;
        }
    }
    m_manual = m_list = false;
    m_tip.clear();
    m_mouseUntil = m_tipUntil = 0;
    m_dirty = true;
    return true;
}

bool CCinemaOSD::TrackMouse(UINT message, POINT point, UINT& command)
{
    command = 0;
    if (!TracksOpen()) return false;
    int hit = -1;
    for (const auto& row : m_trackHits) {
        if (row.rect.PtInRect(point)) {
            hit = row.index;
            break;
        }
    }
    if (message == WM_LBUTTONDOWN || message == WM_LBUTTONDBLCLK) {
        m_trackMouseDown = true;
        m_trackPressed = hit;
        // Defer selection until button-up; no playback click-through.
        return true;
    }
    if (message == WM_LBUTTONUP && m_trackMouseDown) {
        m_trackMouseDown = false;
        if (hit >= 0 && hit == m_trackPressed &&
                hit < static_cast<int>(m_tracks.size())) {
            command = m_tracks[hit].command;
            Dismiss();
        } else if (!m_trackPanel.PtInRect(point)) {
            Dismiss();
        }
        m_trackPressed = -1;
        return true;
    }
    return false;
}

bool CCinemaOSD::Key(UINT key, bool repeat, REFERENCE_TIME& seekTarget, UINT& command)
{
    seekTarget = -1;
    command = 0;
    const auto now = ::GetTickCount64();
    if (TracksOpen()) {
        if (key == VK_RETURN || key == VK_ESCAPE) {
            if (!repeat) {
                if (key == VK_RETURN) command = m_tracks[m_trackSelected].command;
                Dismiss();
            }
            return true;
        }
        if (key == VK_UP || key == VK_DOWN || key == VK_PRIOR || key == VK_NEXT) {
            const int delta = key == VK_UP ? -1 : key == VK_DOWN ? 1 :
                              key == VK_PRIOR ? -8 : 8;
            m_trackSelected = std::clamp(m_trackSelected + delta, 0,
                                         static_cast<int>(m_tracks.size()) - 1);
            m_dirty = true;
            return true;
        }
        if (key == VK_F9) {
            if (repeat) return true;
            CloseTracks();
        } else {
            return false;
        }
    }
    if (key == VK_RETURN || key == VK_F9) {
        if (repeat) return true;
    } else if (key == VK_ESCAPE) {
        if (!WantsDisplay(now)) return false;
        if (repeat) return true;
        Dismiss();
        return true;
    } else if (!(m_list && (key == VK_UP || key == VK_DOWN ||
                            key == VK_PRIOR || key == VK_NEXT))) {
        return false;
    }
    if (key == VK_RETURN) {
        if (m_list && !m_chapters.empty()) {
            seekTarget = m_chapters[m_selected].start;
            Dismiss();
        } else if (WantsDisplay(now)) {
            Dismiss();
        } else {
            m_manual = true;
            m_pauseHidden = false;
        }
    } else if (key == VK_F9) {
        if (m_list) Dismiss();
        else if (m_chapters.empty()) {
            m_tip = L"Aucun chapitre int\u00e9gr\u00e9";
            m_tipUntil = now + 2000;
        } else {
            m_list = true;
            m_selected = (std::max)(0, Current());
            m_tip.clear();
            m_tipUntil = 0;
        }
    } else {
        int delta = key == VK_UP ? -1 : key == VK_DOWN ? 1 :
                    key == VK_PRIOR ? -8 : 8;
        m_selected = std::clamp(m_selected + delta, 0,
                               static_cast<int>(m_chapters.size()) - 1);
    }
    m_dirty = true;
    return true;
}

void CCinemaOSD::Tick(HWND owner, const CRect& picture, const CRect& viewport,
                      bool paused, REFERENCE_TIME position, REFERENCE_TIME duration,
                      IDSMChapterBag* chapters, bool force)
{
    if (picture.Width() < 120 || picture.Height() < 80) {
        Reset();
        return;
    }
    const auto now = ::GetTickCount64();
    m_position = position;
    m_duration = duration;
    if (m_paused != paused) {
        m_paused = paused;
        m_pauseHidden = false;
        m_dirty = true;
    }
    POINT mouse = {};
    if (::GetCursorPos(&mouse)) {
        const bool inside = viewport.PtInRect(mouse) != FALSE;
        const bool edge = inside && (mouse.y >= viewport.bottom - 12 ||
            (mouse.x >= picture.left && mouse.x < picture.right &&
             std::abs(mouse.y - picture.bottom) < 14));
        if (edge && (!m_mouseIn || mouse.x != m_mouse.x || mouse.y != m_mouse.y) &&
            !m_list && !TracksOpen()) {
            m_mouseUntil = now + 4000;
            m_dirty = true;
        }
        m_mouse = mouse;
        m_mouseIn = edge;
    }
    if (now >= m_tipUntil && !m_tip.empty()) {
        m_tip.clear();
        m_dirty = true;
    }
    if (force || WantsDisplay(now)) {
        if (force || m_dirty || !m_visible || picture != m_lastPicture ||
            now - m_lastDraw >= 440) {
            // MPC-BE has already assembled its chapter bag from the active splitter.
            ReadChapters(chapters);
            if (WantsDisplay(now)) {
                Draw(owner, picture);
                m_lastDraw = now;
                m_lastPicture = picture;
                m_dirty = false;
                return;
            }
        }
    }
    if (!WantsDisplay(now)) Hide();
}

void CCinemaOSD::Draw(HWND owner, const CRect& picture)
{
    using namespace Gdiplus;
    const int width = picture.Width(), height = picture.Height();
    if (!EnsureWindow(owner) || !EnsureSurface(width, height)) {
        Hide();
        return;
    }
    const REAL w = static_cast<REAL>(width), h = static_cast<REAL>(height);
    const REAL u = (std::min)(w / 1920.0f, h / 770.0f);
    const int current = Current();
    {
        Bitmap bitmap(width, height, width * 4, PixelFormat32bppPARGB,
                      static_cast<BYTE*>(m_bits));
        Graphics g(&bitmap);
        if (bitmap.GetLastStatus() != Ok || g.GetLastStatus() != Ok) {
            Hide();
            return;
        }
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(PixelOffsetModeHalf);
        g.Clear(Color(0, 0, 0, 0));
        if (m_list && !m_chapters.empty()) {
            const REAL line = 59*u;
            const int count = (std::min)(static_cast<int>(m_chapters.size()),
                                         (std::max)(1, static_cast<int>(h*0.86f/line)));
            const int first = std::clamp(m_selected-count/2, 0,
                                      static_cast<int>(m_chapters.size())-count);
            const REAL top = (h-line*count)/2;
            LinearGradientBrush gradient(PointF(0, 0), PointF(w*.58f, 0),
                                         Color(162, 0, 0, 0), Color(0, 0, 0, 0));
            g.FillRectangle(&gradient, 0.0f, 0.0f, w*.58f, h);
            for (int j = 0; j < count; ++j) {
                const int i = first + j;
                const REAL y = top + line*(j+.5f);
                if (i == current && i != m_selected) {
                    SolidBrush dot(Gold);
                    Pen pen(Shade, u);
                    g.FillEllipse(&dot, w*.018f-4*u, y-4*u, 8*u, 8*u);
                    g.DrawEllipse(&pen, w*.018f-4*u, y-4*u, 8*u, 8*u);
                }
                PutText(g, ChapterLabel(m_chapters[i].name, i), w*.029f, y,
                        29*u, w*.66f, false, i == m_selected,
                        i == m_selected ? Gold : Pale);
            }
        } else {
            const REAL x = w*.023f, right = w-x, y = h-40*u, baseY = y-44*u;
            LinearGradientBrush gradient(PointF(0, h-165*u), PointF(0, h),
                                         Color(0, 0, 0, 0), Color(144, 0, 0, 0));
            g.FillRectangle(&gradient, 0.0f, h-165*u, w, 165*u);
            const time_t now = time(nullptr);
            const REFERENCE_TIME left = m_duration > 0 && m_position >= 0
                ? (std::max)(REFERENCE_TIME(0), m_duration-m_position) : -1;
            Pair(g, L"Heure actuelle", ClockText(now), right-258*u,79*u,u,165*u);
            const auto deadline = left >= 0 && left / TicksPerSecond < 315360000
                ? ClockText(now + static_cast<time_t>(left/TicksPerSecond))
                : L"\u2212\u2212:\u2212\u2212";
            Pair(g, L"Fin pr\u00e9vue", deadline, right-77*u,79*u,u,150*u);
            const REAL cw = 218*u;
            Pair(g,L"Temps \u00e9coul\u00e9",TimeText(m_position),right-cw*2.5f,baseY,u,cw*.83f);
            Pair(g,L"Dur\u00e9e totale",TimeText(m_duration),right-cw*1.5f,baseY,u,cw*.83f);
            Pair(g,L"Temps restant",(left>=0?std::wstring(L"\u2212"):L"")+TimeText(left),
                 right-cw*.5f,baseY,u,cw*.92f);
            for (int j=1; j<=2; ++j)
                PutText(g,L"/",right-cw*j,baseY,30*u,25*u,true,true,Gold);
            if (current>=0)
                PutText(g,ChapterLabel(m_chapters[current].name,current),x,baseY,
                        31*u,right-x-cw*3-35*u,false,true,Gold);
            const REAL full = right-x;
            RectStroke(g,Grey,x,y-3*u,full,6*u,u);
            if (m_duration>0 && m_position>=0) {
                const REAL played = full*static_cast<REAL>(std::clamp(
                    static_cast<double>(m_position)/m_duration, 0.0, 1.0));
                Fill(g,Blue,x,y-3*u,played,6*u);
                for (const auto& ch : m_chapters) {
                    if (ch.start > m_duration) break;
                    const REAL at=x+full*static_cast<REAL>(static_cast<double>(ch.start)/m_duration);
                    RectStroke(g,Pale,at-1.5f*u,y-9*u,3*u,18*u,u);
                }
                // Rounded orange cursor, 10 x 26 reference units.
                const REAL cx=x+played-5*u, cy=y-13*u, d=4*u;
                GraphicsPath cursor;
                cursor.AddArc(cx,cy,d,d,180,90);
                cursor.AddArc(cx+10*u-d,cy,d,d,270,90);
                cursor.AddArc(cx+10*u-d,cy+26*u-d,d,d,0,90);
                cursor.AddArc(cx,cy+26*u-d,d,d,90,90);
                cursor.CloseFigure();
                SolidBrush brush(Gold);
                Pen pen(Shade,2*u);
                g.FillPath(&brush,&cursor);
                g.DrawPath(&pen,&cursor);
            }
        }
        m_trackHits.clear();
        m_trackPanel.SetRectEmpty();
        if (TracksOpen()) {
            const REAL rowFont = 25.6f*u, smallFont = 18.4f*u;
            const std::wstring hint = L"\u2191 \u2193   Entr\u00e9e   \u00c9chap";
            const auto total = std::to_wstring(m_tracks.size());
            const auto maxCount = total + L"\u2013" + total + L" / " + total;
            const REAL hintWidth = TrackTextWidth(hint, smallFont, false);
            const REAL countWidth = TrackTextWidth(maxCount, smallFont, false);
            REAL desiredWidth = (std::max)(TrackTextWidth(m_trackTitle, rowFont, true)+32*u,
                hintWidth + countWidth + 46*u);
            for (const auto& item : m_tracks) {
                desiredWidth = (std::max)(desiredWidth, 60*u +
                    (std::max)(TrackTextWidth(item.name, rowFont, false),
                               TrackTextWidth(item.name, rowFont, true)));
            }
            const auto p = CinemaOSDGeometry::LayoutTracks(
                width, height, static_cast<int>(m_tracks.size()), m_trackSelected, desiredWidth);
            const REAL right = p.x + p.width, bottom = p.y + p.height;
            Fill(g, Color(221, 12, 14, 17), p.x, p.y, p.width, p.height);
            Fill(g, Gold, p.x, p.y, p.width, 2*u);
            PutText(g, m_trackTitle, p.x+15*u, p.y+p.header*.5f, rowFont,
                    p.width-30*u, false, true, Gold);
            m_trackPanel.SetRect(picture.left + static_cast<int>(p.x),
                picture.top + static_cast<int>(p.y),
                picture.left + static_cast<int>(std::ceil(right)),
                picture.top + static_cast<int>(std::ceil(bottom)));
            for (int j = 0; j < p.count; ++j) {
                const int i = p.first + j;
                const REAL rowTop = p.y+p.header+p.row*j, cy = rowTop+p.row*.5f;
                const bool selected = i == m_trackSelected;
                const auto& item = m_tracks[i];
                if (selected) {
                    Fill(g, Color(228, 172, 91, 13), p.x+6*u, rowTop+2*u,
                         p.width-12*u, p.row-4*u);
                }
                if (item.active) {
                    // A fixed mark column distinguishes the active stream
                    // from the orange keyboard selection.
                    Pen check(Gold, 3*u);
                    check.SetLineJoin(LineJoinRound);
                    g.DrawLine(&check, p.x+15*u, cy, p.x+21*u, cy+5*u);
                    g.DrawLine(&check, p.x+21*u, cy+5*u, p.x+32*u, cy-6*u);
                }
                PutText(g, item.name, p.x+43*u, cy, rowFont,
                        p.width-60*u, false, selected, Pale);
                m_trackHits.push_back({CRect(
                    m_trackPanel.left, picture.top+static_cast<int>(rowTop),
                    m_trackPanel.right, picture.top+static_cast<int>(rowTop+p.row)), i});
            }
            const auto count = std::to_wstring(p.first+1) + L"\u2013" +
                std::to_wstring(p.first+p.count) + L" / " + std::to_wstring(m_tracks.size());
            const REAL counterSpace = (std::min)(countWidth+4*u, p.width*.4f);
            PutText(g, hint, p.x+15*u, bottom-p.footer*.5f,
                    smallFont, p.width-counterSpace-40*u, false, false, Pale);
            PutText(g, count, right-15*u-counterSpace*.5f, bottom-p.footer*.5f,
                    smallFont, counterSpace, true, false, Gold);
        }
        if (!m_tip.empty())
            PutText(g,m_tip,w*.5f,h*.5f,28*u,w*.9f,true,true,Gold);
        g.Flush(FlushIntentionSync);
    }
    POINT dst = {picture.left, picture.top}, origin = {};
    SIZE size = {width,height};
    BLENDFUNCTION blend = {AC_SRC_OVER,0,255,AC_SRC_ALPHA};
    HDC screen = ::GetDC(nullptr);
    const BOOL success = screen && ::UpdateLayeredWindow(m_window,screen,&dst,&size,
                           m_dc,&origin,0,&blend,ULW_ALPHA);
    if (screen) ::ReleaseDC(nullptr,screen);
    if (!success) {
        Hide();
        return;
    }
    ::SetWindowPos(m_window, HWND_TOP, 0,0,0,0,
                   SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_SHOWWINDOW);
    m_visible = true;
}
