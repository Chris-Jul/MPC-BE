/*
 * (C) 2003-2006 Gabest
 * (C) 2006-2025 see Authors.txt
 *
 * This file is part of MPC-BE.
 *
 * MPC-BE is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 *
 * MPC-BE is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "stdafx.h"
#include "PPageSheet.h"
#include "controls/DarkTheme.h"
#include <ExtLib/ui/TreePropSheet/PropPageFrameDefault.h>
#include <HighDPI.h>

// CPPageSheet

IMPLEMENT_DYNAMIC(CPPageSheet, CTreePropSheet)

CPPageSheet::CPPageSheet(LPCWSTR pszCaption, CWnd* pParentWnd, UINT idPage)
	: CTreePropSheet(pszCaption, pParentWnd, 0)
{
	int nWidth = 210;

	if (CDPI* pDpi = dynamic_cast<CDPI*>(AfxGetMainWnd())) {
		nWidth = pDpi->ScaleX(nWidth);
	} else {
		// this panel can be created without the main window.
		pDpi = DNew CDPI();
		nWidth = pDpi->ScaleX(nWidth);
		delete pDpi;
	}

	SetTreeWidth(nWidth);

	AddPage(&m_player);
	AddPage(&m_formats);
	AddPage(&m_acceltbl);
	AddPage(&m_mouse);
	AddPage(&m_logo);
	AddPage(&m_interface);
	AddPage(&m_osd);
	AddPage(&m_cinema);
	AddPage(&m_windowsize);
	AddPage(&m_webserver);
	AddPage(&m_playback);
	AddPage(&m_dvd);
	AddPage(&m_tuner);
	AddPage(&m_youtube);
	AddPage(&m_video);
	AddPage(&m_color);
	AddPage(&m_sync);
	AddPage(&m_fullscreen);
	AddPage(&m_audio);
	AddPage(&m_soundprocessing);
	AddPage(&m_subtitles);
	AddPage(&m_subMisc);
	AddPage(&m_substyle);
	AddPage(&m_internalfilters);
	AddPage(&m_externalfilters);
	AddPage(&m_filterspriority);
	AddPage(&m_misc);

	EnableStackedTabs(FALSE);

	SetTreeViewMode(TRUE, TRUE, FALSE);

	if (!idPage) {
		idPage = AfxGetAppSettings().nLastUsedPage;
	}

	if (idPage) {
		for (int i = 0; i < GetPageCount(); i++) {
			if ((GetPage(i) == &m_cinema && idPage == 10127) || GetPage(i)->m_pPSP->pszTemplate == MAKEINTRESOURCEW(idPage)) {
				SetActivePage(i);

				break;
			}
		}
	}
}

CPPageSheet::~CPPageSheet()
{
}

CTreeCtrl* CPPageSheet::CreatePageTreeObject()
{
	return DNew CTreePropSheetTreeCtrl();
}

BEGIN_MESSAGE_MAP(CPPageSheet, CTreePropSheet)
	ON_WM_CONTEXTMENU()
	ON_WM_CTLCOLOR()
	ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

BOOL CPPageSheet::OnInitDialog()
{
	// Tell the TreePropSheet page frame which palette to use before it paints.
	TreePropSheet::CPropPageFrameDefault::s_bDarkMode = DarkTheme::IsActive();
	TreePropSheet::CPropPageFrameDefault::s_clrFace   = DarkTheme::FaceColor();
	TreePropSheet::CPropPageFrameDefault::s_clrText   = DarkTheme::TextColor();

	// Enable per-process dark mode before the standard controls are created.
	DarkTheme::AllowDarkModeForApp();

	BOOL bResult = __super::OnInitDialog();

	if (CTreeCtrl* pTree = GetPageTreeControl()) {
		for (HTREEITEM node = pTree->GetRootItem(); node; node = pTree->GetNextSiblingItem(node)) {
			pTree->Expand(node, TVE_EXPAND);
		}
	}

	if (m_bLockPage) {
		GetPageTreeControl()->EnableWindow (FALSE);
	}

	if (DarkTheme::IsActive()) {
		DarkTheme::EnableForWindow(GetSafeHwnd());
		DarkTheme::ApplyThemeToChildren(GetSafeHwnd());

		if (CTreeCtrl* pTree = GetPageTreeControl()) {
			pTree->SetBkColor(DarkTheme::FaceColor());
			pTree->SetTextColor(DarkTheme::TextColor());
			// Double-buffer the nav tree so it doesn't flicker during the live slider re-tint.
			pTree->SendMessage(TVM_SETEXTENDEDSTYLE, TVS_EX_DOUBLEBUFFER, TVS_EX_DOUBLEBUFFER);
		}
	}

	return bResult;
}

HBRUSH CPPageSheet::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
	HBRUSH hbr = __super::OnCtlColor(pDC, pWnd, nCtlColor);

	if (HBRUSH hbrDark = DarkTheme::OnCtlColor(pDC, nCtlColor)) {
		return hbrDark;
	}

	return hbr;
}

BOOL CPPageSheet::OnEraseBkgnd(CDC* pDC)
{
	if (DarkTheme::IsActive()) {
		CRect rc;
		GetClientRect(rc);
		pDC->FillSolidRect(rc, DarkTheme::FaceColor());
		return TRUE;
	}

	return __super::OnEraseBkgnd(pDC);
}

void CPPageSheet::OnContextMenu(CWnd* /*pWnd*/, CPoint /*point*/)
{
}

// CTreePropSheetTreeCtrl

IMPLEMENT_DYNAMIC(CTreePropSheetTreeCtrl, CTreeCtrl)
CTreePropSheetTreeCtrl::CTreePropSheetTreeCtrl()
{
}

CTreePropSheetTreeCtrl::~CTreePropSheetTreeCtrl()
{
}

BEGIN_MESSAGE_MAP(CTreePropSheetTreeCtrl, CTreeCtrl)
END_MESSAGE_MAP()

// CTreePropSheetTreeCtrl message handlers

BOOL CTreePropSheetTreeCtrl::PreCreateWindow(CREATESTRUCT& cs)
{
	cs.dwExStyle |= WS_EX_CLIENTEDGE;
	//cs.style &= ~TVS_LINESATROOT;

	return __super::PreCreateWindow(cs);
}

#include "MainFrm.h"

namespace {
// The page is self-contained even when MPC-BE uses a satellite language DLL.
struct alignas(DWORD) CinemaDialogTemplate {
    DLGTEMPLATE header;
    WORD menu, windowClass, title, size;
    WCHAR font[13];
};
static_assert(offsetof(CinemaDialogTemplate, menu) == 18);
const CinemaDialogTemplate cinemaDialog = {
    { WS_CHILD | DS_CONTROL | DS_SETFONT, 0, 0, 0, 0, 296, 264 },
    0, 0, 0, 8, L"MS Shell Dlg"
};

struct CinemaRow {
    int section;
    LPCWSTR name;
    int CinemaStyle::*field;
    int high = 1, step = 1, low = 0;
};
constexpr CinemaRow cinemaRows[] = {
    {0,L"Afficher au survol du bord inférieur", &CinemaStyle::mouse},
    {0,L"Afficher automatiquement en pause", &CinemaStyle::pause},
    {0,L"Durée de la barre", &CinemaStyle::seconds,60},
    {0,L"Apparition et disparition en fondu", &CinemaStyle::fade},
    {0,L"Zone d’affichage", &CinemaStyle::window,2},
    {0,L"Notifications de changement de piste", &CinemaStyle::notifications},
    {0,L"Position des notifications", &CinemaStyle::placement,4},
    {1,L"Heure actuelle", &CinemaStyle::clock},
    {1,L"Heure de fin prévue", &CinemaStyle::end},
    {1,L"Temps écoulé", &CinemaStyle::elapsed},
    {1,L"Durée totale", &CinemaStyle::duration},
    {1,L"Temps restant", &CinemaStyle::remaining},
    {1,L"Nom du chapitre en cours", &CinemaStyle::chapter},
    {1,L"Marqueurs de chapitres", &CinemaStyle::markers},
    {2,L"Horloges et temps de lecture", &CinemaStyle::times,150,5,50},
    {2,L"Épaisseur de la barre", &CinemaStyle::bar,150,5,50},
    {2,L"Liste des chapitres", &CinemaStyle::chapters,150,5,50},
    {2,L"Pistes audio", &CinemaStyle::audio,150,5,50},
    {2,L"Sous-titres", &CinemaStyle::subs,150,5,50},
    {3,L"Couleur principale", &CinemaStyle::accent,0},
    {3,L"Opacité des menus", &CinemaStyle::opacity,100,5},
    {3,L"Contour des caractères", &CinemaStyle::outline,200,5},
    {3,L"Marges latérales", &CinemaStyle::horizontal,100},
    {3,L"Marges verticales (base 1080p)", &CinemaStyle::vertical,100,1,20},
    {4,L"Simplifier les langues et masquer les indicateurs entre crochets", &CinemaStyle::simplify},
    {4,L"Afficher les caractéristiques techniques audio", &CinemaStyle::details},
    {4,L"Pistes visibles au maximum", &CinemaStyle::rows,24},
    {4,L"Fermer la liste après validation", &CinemaStyle::close}
};

void CinemaCombo(HWND box, LPCWSTR text, int data, int selected)
{
    const auto index = ::SendMessageW(box, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text));
    ::SendMessageW(box, CB_SETITEMDATA, index, data);
    if (data == selected) ::SendMessageW(box, CB_SETCURSEL, index, 0);
}
}

CPPageCinema::CPPageCinema() : CPPageBase(10127)
{
    m_pPSP->dwFlags |= PSP_DLGINDIRECT | PSP_USETITLE;
    m_pPSP->pResource = &cinemaDialog.header;
    m_pPSP->pszTitle = L"CinemaOSD";
}

HWND CPPageCinema::Add(LPCWSTR type, LPCWSTR caption, DWORD style, int id,
                       int x, int y, int width, int height)
{
    CRect rc(x, y, x+width, y+height);
    ::MapDialogRect(m_hWnd, &rc);
    auto child = ::CreateWindowExW(0, type, caption, WS_CHILD | WS_VISIBLE | style,
        rc.left, rc.top, rc.Width(), rc.Height(), m_hWnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), AfxGetInstanceHandle(), nullptr);
    ::SendMessageW(child, WM_SETFONT, SendMessage(WM_GETFONT), FALSE);
    return child;
}

BOOL CPPageCinema::OnInitDialog()
{
    const BOOL result = CPPageBase::OnInitDialog();
    m_pending = AfxGetAppSettings().cinema;
    constexpr DWORD combo = WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST;
    Add(L"STATIC",L"Profil",0,-1,8,8,43,10);
    auto profile = Add(L"COMBOBOX",L"",combo,ProfileBox,53,5,111,70);
    CinemaCombo(profile,L"Cinéma",0,m_pending.active);
    CinemaCombo(profile,L"Moniteur",1,m_pending.active);
    Add(L"BUTTON",L"Réinitialiser ce profil",WS_TABSTOP,ResetButton,175,4,112,15);
    Add(L"STATIC",L"Réglages",0,-1,8,28,44,10);
    auto section = Add(L"COMBOBOX",L"",combo,SectionBox,53,25,234,100);
    int index=0;
    for (auto title : {L"Comportement",L"Informations visibles",L"Tailles",L"Aspect et marges",L"Audio et sous-titres"})
        CinemaCombo(section,title,index++,0);
    for (int i=0; i<7; ++i) {
        const int y = 49+i*18;
        Add(L"STATIC",L"",0,RowLabel+i,9,y+2,144,11);
        Add(L"COMBOBOX",L"",combo,RowChoice+i,154,y,133,115);
        Add(L"BUTTON",L"",BS_AUTOCHECKBOX | WS_TABSTOP,RowCheck+i,9,y,278,14);
    }
    Add(L"BUTTON",L"",WS_TABSTOP,AccentButton,154,48,133,15);
    Add(L"STATIC",L"Aperçu sur la vidéo",0,-1,9,182,133,11);
    auto preview = Add(L"COMBOBOX",L"",combo,PreviewBox,154,179,133,95);
    index = 0;
    for (auto title : {L"Désactivé",L"Barre et horloges",L"Chapitres",L"Pistes audio",L"Sous-titres"})
        CinemaCombo(preview,title,index++,0);
    Add(L"STATIC",L"",SS_LEFT,KeyText,9,204,278,26);
    Add(L"BUTTON",L"Modifier les raccourcis dans Touches…",WS_TABSTOP,KeysButton,9,235,278,17);
    Populate();
    return result;
}

void CPPageCinema::Populate()
{
    m_loading = true;
    const auto& style = m_pending.Current();
    for (int i=0;i<7;++i) {
        for (auto base : {RowLabel, RowChoice, RowCheck})
            GetDlgItem(base+i)->ShowWindow(SW_HIDE);
    }
    GetDlgItem(AccentButton)->ShowWindow(SW_HIDE);
    int i = -1;
    for (const auto& row : cinemaRows) {
        if (row.section != m_section) continue;
        ++i;
        const int value = style.*row.field;
        if (row.high == 1) {
            SetDlgItemText(RowCheck+i, row.name);
            CheckDlgButton(RowCheck+i, value ? BST_CHECKED : BST_UNCHECKED);
            GetDlgItem(RowCheck+i)->ShowWindow(SW_SHOW);
            continue;
        }
        SetDlgItemText(RowLabel+i,row.name);
        GetDlgItem(RowLabel+i)->ShowWindow(SW_SHOW);
        CString label;
        if (row.field == &CinemaStyle::accent) {
            label.Format(L"Choisir…  #%02X%02X%02X", GetRValue(value),GetGValue(value),GetBValue(value));
            SetDlgItemText(AccentButton,label);
            GetDlgItem(AccentButton)->ShowWindow(SW_SHOW);
            continue;
        }
        auto box = ::GetDlgItem(m_hWnd,RowChoice+i);
        ::SendMessageW(box,CB_RESETCONTENT,0,0);
        if (row.field == &CinemaStyle::window) {
            CinemaCombo(box,L"Image vidéo",0,value);
            CinemaCombo(box,L"Fenêtre du lecteur",1,value);
        } else if (row.field == &CinemaStyle::placement) {
            int k=0;
            for (auto title : {L"Position d’origine",L"En haut à gauche",L"En haut à droite",L"En bas à gauche",L"En bas à droite"})
                CinemaCombo(box,title,k++,value);
        } else {
            for (int k=row.low;k<=row.high;++k) {
                if (k!=value && (k-row.low)%row.step) continue;
                if (row.field == &CinemaStyle::seconds) {
                    if (k) label.Format(L"%d s",k);
                    else label=L"Jusqu’au prochain appui";
                } else if (row.field == &CinemaStyle::rows) {
                    if (k) label.Format(L"%d",k);
                    else label=L"Automatique";
                } else if (row.field == &CinemaStyle::horizontal) label.Format(L"%d,%d %%", k/10,k%10);
                else if (row.field == &CinemaStyle::vertical) label.Format(L"%d px",k);
                else label.Format(L"%d %%",k);
                CinemaCombo(box,label,k,value);
            }
        }
        ::ShowWindow(box,SW_SHOW);
    }
    m_loading = false;
}

void CPPageCinema::Preview(bool enabled)
{
    if (auto frame = AfxFindMainFrame()) {
        const int kind = enabled && m_active ? static_cast<int>(SendDlgItemMessage(PreviewBox,CB_GETCURSEL)) : 0;
        frame->CinemaPreview(GetParent()->GetSafeHwnd(),m_pending.Current(),kind);
    }
}

BOOL CPPageCinema::OnSetActive()
{
    const BOOL result = CPPageBase::OnSetActive();
    AfxGetAppSettings().nLastUsedPage = 10127;
    m_active = true;
    CString keys;
    keys.Format(L"CinemaOSD   %s       Chapitres   %s\r\nAudio   %s       Sous-titres   %s",
        CPPageAccelTbl::MakeAccelShortcutLabel(CinemaToggleId).GetString(),
        CPPageAccelTbl::MakeAccelShortcutLabel(CinemaChaptersId).GetString(),
        CPPageAccelTbl::MakeAccelShortcutLabel(ID_MENU_AUDIOLANG).GetString(),
        CPPageAccelTbl::MakeAccelShortcutLabel(ID_MENU_SUBTITLELANG).GetString());
    SetDlgItemText(KeyText,keys);
    Preview(true);
    return result;
}

BOOL CPPageCinema::OnKillActive()
{
    m_active = false;
    Preview(false);
    return CPPageBase::OnKillActive();
}

BOOL CPPageCinema::OnApply()
{
    AfxGetAppSettings().cinema = m_pending;
    return CPPageBase::OnApply();
}

BOOL CPPageCinema::OnCommand(WPARAM wp, LPARAM lp)
{
    const int id = LOWORD(wp);
    const int code = HIWORD(wp);
    if (m_loading || !lp || (code != BN_CLICKED && code != CBN_SELCHANGE))
        return CPPageBase::OnCommand(wp,lp);
    const auto choice = [this,id]() {
        auto n = SendDlgItemMessage(id,CB_GETCURSEL);
        return static_cast<int>(SendDlgItemMessage(id,CB_GETITEMDATA,n));
    };
    auto& style = m_pending.profiles[m_pending.active];
    if (id == KeysButton) {
        auto sheet = static_cast<CPropertySheet*>(GetParent());
        for (int i=0;i<sheet->GetPageCount();++i) {
            if (sheet->GetPage(i)->m_pPSP->pszTemplate == MAKEINTRESOURCEW(IDD_PPAGEACCELTBL)) {
                sheet->SetActivePage(i);
                break;
            }
        }
        return TRUE;
    } else if (id == SectionBox) {
        m_section = choice();
        Populate();
        return TRUE;
    } else if (id == PreviewBox) {
        Preview(true);
        return TRUE;
    } else if (id == ProfileBox) {
        m_pending.active = std::clamp(choice(),0,1);
        Populate();
    } else if (id == ResetButton) {
        m_pending.Reset(m_pending.active);
        Populate();
    } else if (id == AccentButton) {
        CColorDialog picker(style.accent, CC_FULLOPEN | CC_RGBINIT, this);
        if (picker.DoModal() != IDOK) return TRUE;
        style.accent = picker.GetColor();
        Populate();
    } else if ((id >= RowChoice && id < RowChoice+7) || (id >= RowCheck && id < RowCheck+7)) {
        int i = 0;
        for (const auto& row : cinemaRows) {
            if (row.section != m_section) continue;
            if (id == RowChoice+i || id == RowCheck+i) {
                style.*row.field = row.high == 1 ? IsDlgButtonChecked(id) == BST_CHECKED : choice();
                break;
            }
            ++i;
        }
    } else return CPPageBase::OnCommand(wp,lp);
    SetModified(TRUE);
    Preview(true);
    return TRUE;
}
