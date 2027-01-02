// CinemaOSD 0.4 - GPL-3.0-or-later
#pragma once
#include "PPageBase.h"
#include "CinemaSettings.h"

class CPPageCinema final : public CPPageBase {
    CinemaSettings m_pending;
    enum { ProfileBox=3010, SectionBox, PreviewBox, ResetButton, KeysButton,
           KeyText, RowLabel=3100, RowChoice=3200, RowCheck=3300, AccentButton=3400 };
    bool m_loading = false;
    bool m_active = false;
    int m_section = 0;
    HWND Add(LPCWSTR type, LPCWSTR caption, DWORD style, int id,
             int x, int y, int width, int height);
    void Populate();
    void Preview(bool enabled);
public:
    CPPageCinema();
    BOOL OnInitDialog() override;
    BOOL OnSetActive() override;
    BOOL OnKillActive() override;
    BOOL OnApply() override;
    BOOL OnCommand(WPARAM wParam, LPARAM lParam) override;
};
