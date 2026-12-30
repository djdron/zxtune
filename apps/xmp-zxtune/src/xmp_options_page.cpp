/*
XMPlay ZXTune input plugin by djdron (C) 2015 - 2026

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#define NOMINMAX
#include "xmp_options_page.h"
#include "resource.h"

#include <commctrl.h>

#include <algorithm>
#include <cstdlib>

#ifndef WM_DPICHANGED_AFTERPARENT
#define WM_DPICHANGED_AFTERPARENT 0x02E3
#endif

static bool updating = false; // controls are being changed by the program

static LRESULT Send(HWND wnd, int id, UINT msg, WPARAM w = 0, LPARAM l = 0)
{
	return SendDlgItemMessageA(wnd, id, msg, w, l);
}

static void UpdateStereoValue(HWND wnd)
{
	const std::string text = std::to_string(Send(wnd, IDC_STEREO_SEPARATION, TBM_GETPOS)) + "%";
	SetDlgItemTextA(wnd, IDC_STEREO_VALUE, text.c_str());
}

static void SetValue(HWND wnd, const Option& o, int value)
{
	if(o.type == Option::CHECKBOX)
	{
		Send(wnd, o.control_id, BM_SETCHECK, value ? BST_CHECKED : BST_UNCHECKED);
		return;
	}
	if(o.type == Option::SLIDER)
	{
		Send(wnd, o.control_id, TBM_SETPOS, TRUE, value);
		UpdateStereoValue(wnd);
		return;
	}
	for(size_t i = 0; i < o.values.size(); ++i)
	{
		if(o.values[i].value == value)
		{
			Send(wnd, o.control_id, CB_SETCURSEL, i);
			return;
		}
	}
	SetDlgItemTextA(wnd, o.control_id, std::to_string(value).c_str());
}

static int GetValue(HWND wnd, const Option& o)
{
	if(o.type == Option::CHECKBOX)
		return Send(wnd, o.control_id, BM_GETCHECK) == BST_CHECKED;
	if(o.type == Option::SLIDER)
		return int(Send(wnd, o.control_id, TBM_GETPOS));
	if(o.type == Option::LIST || o.type == Option::NUMBER_LIST)
	{
		const LRESULT i = Send(wnd, o.control_id, CB_GETCURSEL);
		return i >= 0 && size_t(i) < o.values.size() ? o.values[i].value : o.def;
	}
	char text[64] = {};
	GetDlgItemTextA(wnd, o.control_id, text, sizeof(text));
	char* end = text;
	const long value = strtol(text, &end, 10);
	return end == text ? o.def : std::max<long>(o.min, std::min<long>(o.max, value));
}

static void FillValues(HWND wnd, const Option& o)
{
	for(const auto& v : o.values)
	{
		const std::string text = o.type == Option::NUMBER_LIST && v.value ? std::to_string(v.value) + " " + v.name : v.name;
		Send(wnd, o.control_id, CB_ADDSTRING, 0, (LPARAM)text.c_str());
	}
	if(o.type == Option::NUMBER)
		Send(wnd, o.control_id, EM_SETLIMITTEXT, 9);
	if(o.type == Option::SLIDER)
	{
		Send(wnd, o.control_id, TBM_SETRANGE, FALSE, MAKELPARAM(o.min, o.max));
		Send(wnd, o.control_id, TBM_SETPAGESIZE, 0, 10);
	}
}

static void SetFormatChecked(HWND wnd, int item, bool checked)
{
	LVITEMA i = {};
	i.stateMask = LVIS_STATEIMAGEMASK;
	i.state = INDEXTOSTATEIMAGEMASK(checked ? 2 : 1);
	Send(wnd, IDC_FORMATS, LVM_SETITEMSTATE, item, (LPARAM)&i);
}

static bool IsFormatChecked(HWND wnd, int item)
{
	return (Send(wnd, IDC_FORMATS, LVM_GETITEMSTATE, item, LVIS_STATEIMAGEMASK) >> 12) == 2;
}

static void ResizeColumns(HWND wnd)
{
	RECT r = {};
	GetClientRect(GetDlgItem(wnd, IDC_FORMATS), &r);
	Send(wnd, IDC_FORMATS, LVM_SETCOLUMNWIDTH, 0, LVSCW_AUTOSIZE);
	// IDs up to 4 characters are always visible, the longer ones are cut and shown in the tooltip
	int max_text = 0, max_short_text = 0;
	for(const auto& f : Formats())
	{
		const int text = int(Send(wnd, IDC_FORMATS, LVM_GETSTRINGWIDTHA, 0, (LPARAM)f.id.c_str()));
		max_text = std::max(max_text, text);
		if(f.id.length() <= 4)
			max_short_text = std::max(max_short_text, text);
	}
	const int id_width = int(Send(wnd, IDC_FORMATS, LVM_GETCOLUMNWIDTH, 0)) - max_text + max_short_text;
	Send(wnd, IDC_FORMATS, LVM_SETCOLUMNWIDTH, 0, id_width);
	// long descriptions are accessible by the horizontal scrolling
	Send(wnd, IDC_FORMATS, LVM_SETCOLUMNWIDTH, 1, LVSCW_AUTOSIZE);
	if(Send(wnd, IDC_FORMATS, LVM_GETCOLUMNWIDTH, 1) < r.right - id_width)
		Send(wnd, IDC_FORMATS, LVM_SETCOLUMNWIDTH, 1, r.right - id_width);
}

static void FillFormats(HWND wnd)
{
	const DWORD style = LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_LABELTIP | LVS_EX_INFOTIP;
	Send(wnd, IDC_FORMATS, LVM_SETEXTENDEDLISTVIEWSTYLE, style, style);
	LVCOLUMNA c = {};
	c.mask = LVCF_TEXT;
	c.pszText = const_cast<char*>("Format");
	Send(wnd, IDC_FORMATS, LVM_INSERTCOLUMNA, 0, (LPARAM)&c);
	c.pszText = const_cast<char*>("Description");
	Send(wnd, IDC_FORMATS, LVM_INSERTCOLUMNA, 1, (LPARAM)&c);

	const auto& formats = Formats();
	for(size_t n = 0; n < formats.size(); ++n)
	{
		LVITEMA i = {};
		i.mask = LVIF_TEXT;
		i.iItem = int(n);
		i.pszText = const_cast<char*>(formats[n].id.c_str());
		Send(wnd, IDC_FORMATS, LVM_INSERTITEMA, 0, (LPARAM)&i);
		i.iSubItem = 1;
		i.pszText = const_cast<char*>(formats[n].description.c_str());
		Send(wnd, IDC_FORMATS, LVM_SETITEMA, 0, (LPARAM)&i);
		SetFormatChecked(wnd, int(n), formats[n].enabled);
	}
	ResizeColumns(wnd);
}

static void EnableCustomClock(HWND wnd)
{
	for(const auto& o : Options())
	{
		if(o.control_id == IDC_AYM_CLOCK)
			EnableWindow(GetDlgItem(wnd, IDC_AYM_CUSTOM_CLOCK), GetValue(wnd, o) == 0);
	}
}

static void Changed(HWND wnd)
{
	if(!updating)
		EnableWindow(GetDlgItem(wnd, IDC_APPLY), TRUE);
}

static void CheckAllFormats(HWND wnd, bool checked)
{
	for(size_t i = 0; i < Formats().size(); ++i)
		SetFormatChecked(wnd, int(i), checked);
}

static void Apply(HWND wnd)
{
	updating = true;
	for(auto& o : Options())
	{
		o.value = GetValue(wnd, o);
		SetValue(wnd, o, o.value); // it could be out of range
	}
	updating = false;
	auto& formats = Formats();
	for(size_t i = 0; i < formats.size(); ++i)
		formats[i].enabled = IsFormatChecked(wnd, int(i));
	SaveOptions();
	EnableWindow(GetDlgItem(wnd, IDC_APPLY), FALSE);
}

INT_PTR CALLBACK OptionsPageProc(HWND wnd, UINT msg, WPARAM w, LPARAM l)
{
	switch(msg)
	{
	case WM_INITDIALOG:
		updating = true;
		for(const auto& o : Options())
		{
			FillValues(wnd, o);
			SetValue(wnd, o, o.value);
		}
		EnableCustomClock(wnd);
		FillFormats(wnd);
		updating = false;
		EnableWindow(GetDlgItem(wnd, IDC_APPLY), FALSE);
		return TRUE;

	case WM_DPICHANGED_AFTERPARENT:
		ResizeColumns(wnd);
		return TRUE;

	case WM_COMMAND:
		switch(LOWORD(w))
		{
		case IDC_APPLY:
			Apply(wnd);
			return TRUE;
		case IDC_FORMATS_ALL:
		case IDC_FORMATS_NONE:
			CheckAllFormats(wnd, LOWORD(w) == IDC_FORMATS_ALL);
			return TRUE;
		case IDC_DEFAULTS:
			for(const auto& o : Options())
				SetValue(wnd, o, o.def);
			EnableCustomClock(wnd);
			CheckAllFormats(wnd, true);
			Changed(wnd);
			return TRUE;
		}
		for(const auto& o : Options())
		{
			if(o.control_id != LOWORD(w))
				continue;
			const WORD code = HIWORD(w);
			if(o.type == Option::CHECKBOX ? code == BN_CLICKED
				: o.type == Option::NUMBER ? code == EN_CHANGE
				: code == CBN_SELCHANGE)
				Changed(wnd);
			if(o.control_id == IDC_AYM_CLOCK)
				EnableCustomClock(wnd);
			return TRUE;
		}
		break;

	case WM_HSCROLL:
		if((HWND)l == GetDlgItem(wnd, IDC_STEREO_SEPARATION))
		{
			UpdateStereoValue(wnd);
			Changed(wnd);
			return TRUE;
		}
		break;

	case WM_NOTIFY:
		{
			const NMHDR* hdr = (const NMHDR*)l;
			if(hdr->idFrom == IDC_FORMATS && hdr->code == LVN_ITEMCHANGED)
			{
				const NMLISTVIEW* n = (const NMLISTVIEW*)l;
				if((n->uChanged & LVIF_STATE) && ((n->uNewState ^ n->uOldState) & LVIS_STATEIMAGEMASK))
					Changed(wnd);
			}
		}
		break;
	}
	return FALSE;
}
