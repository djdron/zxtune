// Minimal XMPlay replacement: opens and plays files using the plugin, prints everything the plugin returns
// usage: xmp_host <plugin.dll> <min count of played files> <files...>
//        xmp_host <plugin.dll> options <screenshot.bmp> - checks the options page, the changed options are stored
//        xmp_host <plugin.dll> apply <file> - checks that options are applied while playing, the file should be AY/YM with stereo sound
// config is stored in the file specified by XMP_HOST_CONFIG environment variable

#define NOMINMAX
#include <xmpin.h>
#include <commctrl.h>
#include "../src/resource.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <string>
#include <vector>

// the same look of controls as in XMPlay
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")

struct File
{
	std::string name;
	std::vector<char> data;
	size_t pos;
};
static File* F(XMPFILE file) { return static_cast<File*>(file); }

static int allocated = 0; // memory blocks and files
static int failures = 0;
static float track_length = 0.f;

#define CHECK(c) do { if(!(c)) { ++failures; printf("CHECK FAILED: %s\n", #c); } } while(0)

static void* WINAPI Alloc(DWORD len) { ++allocated; return malloc(len); }
static void WINAPI Free(void* mem) { --allocated; free(mem); }
static DWORD WINAPI GetVersion_() { return 0x04020000; }
static char* WINAPI FormatInfoText(char* buf, const char* name, const char* value)
{
	return buf + sprintf(buf, "%s\t%s\r", name ? name : "", value);
}

static XMPFILE WINAPI Open(const char* name)
{
	FILE* f = fopen(name, "rb");
	if(!f)
		return NULL;
	File* file = new File{name, {}, 0};
	char buf[65536];
	while(size_t got = fread(buf, 1, sizeof(buf), f))
		file->data.insert(file->data.end(), buf, buf + got);
	fclose(f);
	++allocated;
	return file;
}
static void WINAPI Close(XMPFILE file) { --allocated; delete F(file); }
static DWORD WINAPI GetType(XMPFILE) { return XMPFILE_TYPE_FILE; }
static DWORD WINAPI GetSize(XMPFILE file) { return F(file)->data.size(); }
static const char* WINAPI GetFilename(XMPFILE file) { return F(file)->name.c_str(); }
static DWORD WINAPI Read(XMPFILE file, void* buf, DWORD len)
{
	File* f = F(file);
	len = std::min<size_t>(len, f->data.size() - f->pos);
	memcpy(buf, f->data.data() + f->pos, len);
	f->pos += len;
	return len;
}
static BOOL WINAPI Seek(XMPFILE file, DWORD pos)
{
	if(pos > F(file)->data.size())
		return FALSE;
	F(file)->pos = pos;
	return TRUE;
}

static void WINAPI SetLength(float length, BOOL) { track_length = length; }
static BOOL WINAPI UpdateTitle(const char*) { return TRUE; }

static std::map<std::string, std::string> config;
static std::string ConfigKey(const char* section, const char* key) { return std::string(section) + "/" + key; }
static DWORD WINAPI ConfigGetString(const char* section, const char* key, char* data, DWORD size)
{
	const auto it = config.find(ConfigKey(section, key));
	if(it == config.end())
		return 0;
	// the same as XMPlay does: the returned size doesn't include the terminating zero
	const DWORD length = it->second.length();
	if(!data)
		return length;
	if(!size)
		return 0;
	size = std::min(size - 1, length);
	memcpy(data, it->second.c_str(), size);
	data[size] = 0;
	return size;
}
static BOOL WINAPI ConfigGetInt(const char* section, const char* key, int* data)
{
	const auto it = config.find(ConfigKey(section, key));
	if(it == config.end())
		return FALSE;
	*data = atoi(it->second.c_str());
	return TRUE;
}
static BOOL WINAPI ConfigSet(const char* section, const char* key, const void* data, DWORD)
{
	CHECK(!data); // only deletion is used
	config.erase(ConfigKey(section, key));
	return TRUE;
}
static BOOL WINAPI ConfigSetString(const char* section, const char* key, const char* data)
{
	config[ConfigKey(section, key)] = data;
	return TRUE;
}
static BOOL WINAPI ConfigSetInt(const char* section, const char* key, const int* data)
{
	config[ConfigKey(section, key)] = std::to_string(*data);
	return TRUE;
}
static void LoadConfig()
{
	const char* name = getenv("XMP_HOST_CONFIG");
	std::ifstream file(name ? name : "");
	for(std::string line; std::getline(file, line);)
	{
		const size_t pos = line.find('=');
		if(pos != std::string::npos)
			config[line.substr(0, pos)] = line.substr(pos + 1);
	}
}
static void SaveConfig()
{
	if(const char* name = getenv("XMP_HOST_CONFIG"))
	{
		std::ofstream file(name);
		for(const auto& c : config)
			file << c.first << "=" << c.second << "\n";
	}
}

static XMPFUNC_REGISTRY func_registry;
static XMPFUNC_IN func_in;
static XMPFUNC_MISC func_misc;
static XMPFUNC_FILE func_file;
static XMPFUNC_TEXT func_text;

static void* WINAPI GetFace(DWORD face)
{
	switch(face)
	{
	case XMPFUNC_IN_FACE: return &func_in;
	case XMPFUNC_MISC_FACE: return &func_misc;
	case XMPFUNC_FILE_FACE: return &func_file;
	case XMPFUNC_TEXT_FACE: return &func_text;
	case XMPFUNC_REGISTRY_FACE: return &func_registry;
	}
	return NULL;
}

// tags are pairs of null-terminated names and values, terminated by null
static const char* PrintTags(const char* tags)
{
	while(*tags)
	{
		const char* value = tags + strlen(tags) + 1;
		printf("|%s=%s", tags, value);
		CHECK(*value);
		tags = value + strlen(value) + 1;
	}
	return tags + 1;
}

static void PrintText(const char* title, std::string text)
{
	std::replace(text.begin(), text.end(), '\r', '~');
	std::replace(text.begin(), text.end(), '\n', '~');
	std::replace(text.begin(), text.end(), '\t', ' ');
	printf("  %s: %s\n", title, text.c_str());
}

struct Played
{
	unsigned long long hash = 1469598103934665603ull;
	size_t samples = 0;
	float peak = 0.f;
};
static bool Play(XMPIN* plugin, double seconds, Played& res)
{
	float buf[2*1000];
	size_t rest = size_t(seconds*44100);
	while(rest)
	{
		const DWORD count = 2*std::min<size_t>(rest, 1000);
		const DWORD got = plugin->Process(buf, count);
		CHECK(got <= count);
		for(DWORD i = 0; i < got; ++i)
		{
			res.hash = (res.hash ^ (unsigned short)lrint(buf[i]*32768)) * 1099511628211ull;
			res.peak = std::max(res.peak, std::fabs(buf[i]));
		}
		res.samples += got/2;
		rest -= got/2;
		if(got < count)
			return false;
	}
	return true;
}

static bool Test(XMPIN* plugin, const char* name)
{
	XMPFILE file = Open(name);
	if(!file)
	{
		CHECK(!"file exists");
		return false;
	}
	printf("%s|ours=%d", name, plugin->CheckFile(name, file));
	Seek(file, 0);

	float* lengths = NULL;
	char* tags = NULL;
	const DWORD subsongs = plugin->GetFileInfo(name, file, &lengths, &tags);
	printf("|subsongs=%u\n", (unsigned)subsongs);
	if(subsongs)
	{
		CHECK(lengths && tags);
		const char* t = tags;
		for(DWORD i = 0; i < subsongs; ++i)
		{
			printf(" #%u len=%.3f", (unsigned)i + 1, lengths[i]);
			t = PrintTags(t);
			printf("\n");
		}
		Free(lengths);
		Free(tags);
	}
	Seek(file, 0);
	const DWORD opened = plugin->Open(name, file);
	Close(file); // the plugin should not use it anymore
	CHECK(opened == (subsongs ? 2 : 0));
	if(!opened)
		return false;

	XMPFORMAT format = {};
	plugin->SetFormat(&format);
	CHECK(format.rate == 44100 && format.chan == 2);
	float total = 0;
	CHECK(plugin->GetSubSongs(&total) == subsongs);

	bool sound = false;
	std::vector<char> buf(40000);
	for(DWORD i = 0; i < subsongs; ++i)
	{
		if(i)
			CHECK(plugin->SetPosition(XMPIN_POS_SUBSONG | i) == 0.0);
		const float length = track_length;
		Played played;
		Play(plugin, 8, played);
		CHECK(plugin->SetPosition(DWORD(length*1000/2)) >= 0.0);
		Play(plugin, 2, played);
		CHECK(plugin->SetPosition(0) == 0.0);
		Play(plugin, 1, played);
		printf(" >%u len=%.3f %u peak=%.3f %016llx\n", (unsigned)i + 1, length, (unsigned)played.samples, played.peak, played.hash);
		sound |= played.peak > 0;

		char* tags = plugin->GetTags();
		CHECK(tags);
		Free(tags);
		if(i < 2)
		{
			plugin->GetInfoText(&buf[0], NULL);
			PrintText("info", &buf[0]);
			plugin->GetGeneralInfo(&buf[0]);
			PrintText("general", &buf[0]);
			buf[0] = 0;
			plugin->GetMessage(&buf[0]);
			PrintText("message", &buf[0]);
		}
	}
	CHECK(plugin->SetPosition(XMPIN_POS_SUBSONG | subsongs) < 0.0);
	plugin->Close();
	return sound;
}

static void SaveScreenshot(HWND wnd, const char* name)
{
	RECT r;
	GetClientRect(wnd, &r);
	const HDC wnd_dc = GetDC(wnd);
	const HDC dc = CreateCompatibleDC(wnd_dc);
	BITMAPINFO info = {};
	info.bmiHeader.biSize = sizeof(info.bmiHeader);
	info.bmiHeader.biWidth = r.right;
	info.bmiHeader.biHeight = r.bottom;
	info.bmiHeader.biPlanes = 1;
	info.bmiHeader.biBitCount = 32;
	void* bits = NULL;
	const HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, NULL, 0);
	const HGDIOBJ old = SelectObject(dc, bitmap);
	CHECK(PrintWindow(wnd, dc, PW_CLIENTONLY));
	GdiFlush();
	const DWORD size = r.right*r.bottom*4;
	BITMAPFILEHEADER header = { 0x4d42 };
	header.bfOffBits = sizeof(header) + sizeof(info.bmiHeader);
	header.bfSize = header.bfOffBits + size;
	std::ofstream file(name, std::ios::binary);
	file.write((const char*)&header, sizeof(header));
	file.write((const char*)&info.bmiHeader, sizeof(info.bmiHeader));
	file.write((const char*)bits, size);
	SelectObject(dc, old);
	DeleteObject(bitmap);
	DeleteDC(dc);
	ReleaseDC(wnd, wnd_dc);
}

static HWND page = NULL;
static HWND Item(int id) { return GetDlgItem(page, id); }
static bool ApplyEnabled() { return IsWindowEnabled(Item(IDC_APPLY)) != 0; }
static void Click(int id) { SendMessage(Item(id), BM_CLICK, 0, 0); }
static void Select(int id, int index)
{
	SendMessage(Item(id), CB_SETCURSEL, index, 0);
	SendMessage(page, WM_COMMAND, MAKEWPARAM(id, CBN_SELCHANGE), (LPARAM)Item(id));
}
static std::string ItemText(int id)
{
	char text[256] = {};
	GetDlgItemTextA(page, id, text, sizeof(text));
	return text;
}
static void ProcessMessages()
{
	MSG msg;
	while(PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
}
static void TestOptions(HMODULE dll, XMPIN* plugin, const char* screenshot)
{
	InitCommonControls();
	CHECK(plugin->flags & XMPIN_FLAG_OPTIONS);
	const HWND host = CreateWindowA("STATIC", "options", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 0, 0, 600, 500, NULL, NULL, NULL, NULL);
	page = CreateDialogParamA(dll, MAKEINTRESOURCEA(1000), host, plugin->Options, 0);
	CHECK(page);
	if(!page)
		return;
	ShowWindow(page, SW_SHOW);
	ProcessMessages();
	SaveScreenshot(page, screenshot);

	const HWND formats = Item(IDC_FORMATS);
	const int count = ListView_GetItemCount(formats);
	printf("%d formats\n", count);
	CHECK(count > 100);
	CHECK(ListView_GetCheckState(formats, 0) && ListView_GetCheckState(formats, count - 1));
	CHECK(!ApplyEnabled());
	CHECK(config.empty());

	Click(IDC_INTERPOLATION);
	CHECK(ApplyEnabled());
	SetDlgItemTextA(page, IDC_DURATION, "99999");
	SetDlgItemTextA(page, IDC_SAA_CLOCK, "");
	CHECK(!IsWindowEnabled(Item(IDC_AYM_CUSTOM_CLOCK)));
	Select(IDC_AYM_CLOCK, 5);
	CHECK(ItemText(IDC_AYM_CLOCK) == "Custom");
	CHECK(IsWindowEnabled(Item(IDC_AYM_CUSTOM_CLOCK)));
	SetDlgItemTextA(page, IDC_AYM_CUSTOM_CLOCK, "1234567");
	SendMessage(Item(IDC_AYM_LAYOUT), CB_SETCURSEL, 6, 0);
	Click(IDC_APPLY);
	CHECK(!ApplyEnabled());
	CHECK(ItemText(IDC_DURATION) == "3600");
	CHECK(ItemText(IDC_SAA_CLOCK) == "8000000");
	CHECK(config["ZXTune/DefaultDuration"] == "3600");
	CHECK(config["ZXTune/SAA.ClockRate"] == "8000000");
	CHECK(config["ZXTune/AYM.ClockRate"] == "0");
	CHECK(config["ZXTune/AYM.CustomClockRate"] == "1234567");
	Select(IDC_AYM_CLOCK, 1);
	CHECK(!IsWindowEnabled(Item(IDC_AYM_CUSTOM_CLOCK)));
	Click(IDC_APPLY);
	CHECK(config["ZXTune/AYM.ClockRate"] == "1773400");
	CHECK(config["ZXTune/AYM.CustomClockRate"] == "1234567");
	Select(IDC_AYM_CLOCK, 5);
	CHECK(config["ZXTune/AYM.Layout"] == "6");
	CHECK(config["ZXTune/Interpolation"] == "1");
	CHECK(!config.count("ZXTune/DisabledFormats"));

	Click(IDC_FORMATS_NONE);
	CHECK(ApplyEnabled());
	CHECK(!ListView_GetCheckState(formats, count - 1));
	Click(IDC_APPLY);
	CHECK(config["ZXTune/DisabledFormats"].length() == size_t(count*9 - 1));

	Click(IDC_DEFAULTS);
	CHECK(ApplyEnabled());
	Click(IDC_APPLY);
	CHECK(config["ZXTune/DefaultDuration"] == "180");
	CHECK(config["ZXTune/AYM.ClockRate"] == "1750000");
	CHECK(ItemText(IDC_AYM_CLOCK) == "1750000 Pentagon");
	CHECK(!IsWindowEnabled(Item(IDC_AYM_CUSTOM_CLOCK)));
	CHECK(!config.count("ZXTune/DisabledFormats"));

	// for the next run: no SID files, no unknown duration above 7 seconds
	for(int i = 0; i < count; ++i)
	{
		char id[64] = {};
		ListView_GetItemText(formats, i, 0, id, sizeof(id));
		if(!strcmp(id, "SID"))
			ListView_SetCheckState(formats, i, FALSE);
	}
	CHECK(ApplyEnabled());
	SetDlgItemTextA(page, IDC_DURATION, "7");
	Click(IDC_APPLY);
	CHECK(config["ZXTune/DisabledFormats"].length() == 8);
	DestroyWindow(host);
	ProcessMessages();
}

// maximal difference between channels
static float StereoWidth(XMPIN* plugin, double seconds, float& peak)
{
	std::vector<float> buf(2*size_t(seconds*44100));
	const DWORD got = plugin->Process(buf.data(), buf.size());
	CHECK(got == buf.size());
	float width = 0;
	peak = 0;
	for(DWORD i = 0; i + 1 < got; i += 2)
	{
		width = std::max(width, std::fabs(buf[i] - buf[i + 1]));
		peak = std::max(peak, std::fabs(buf[i]));
	}
	return width;
}
static void TestApply(HMODULE dll, XMPIN* plugin, const char* name)
{
	InitCommonControls();
	const HWND host = CreateWindowA("STATIC", "options", WS_OVERLAPPEDWINDOW, 0, 0, 600, 500, NULL, NULL, NULL, NULL);
	page = CreateDialogParamA(dll, MAKEINTRESOURCEA(1000), host, plugin->Options, 0);
	XMPFILE file = Open(name);
	CHECK(page && file);
	if(!page || !file)
		return;
	const DWORD opened = plugin->Open(name, file);
	Close(file);
	CHECK(opened);
	if(!opened)
		return;
	const auto SetLayout = [](int layout)
	{
		Select(IDC_AYM_LAYOUT, layout);
		CHECK(ApplyEnabled());
		Click(IDC_APPLY);
	};
	float peak = 0;
	const float stereo = StereoWidth(plugin, 3, peak);
	CHECK(stereo > 0.01f);
	SetLayout(6);
	StereoWidth(plugin, 0.5, peak); // rendered before
	const float mono = StereoWidth(plugin, 3, peak);
	CHECK(mono < 0.001f && peak > 0.01f);
	SetLayout(0);
	StereoWidth(plugin, 0.5, peak);
	const float restored = StereoWidth(plugin, 3, peak);
	CHECK(restored > 0.01f);
	const auto SetSeparation = [](int value)
	{
		SendMessage(Item(IDC_STEREO_SEPARATION), TBM_SETPOS, TRUE, value);
		SendMessage(page, WM_HSCROLL, TB_ENDTRACK, (LPARAM)Item(IDC_STEREO_SEPARATION));
	};
	SetSeparation(0);
	CHECK(ItemText(IDC_STEREO_VALUE) == "0%");
	CHECK(ApplyEnabled());
	Click(IDC_APPLY);
	StereoWidth(plugin, 0.5, peak);
	const float mixed = StereoWidth(plugin, 3, peak);
	CHECK(mixed == 0.f && peak > 0.01f);
	CHECK(config["ZXTune/StereoSeparation"] == "0");
	Click(IDC_DEFAULTS);
	CHECK(ItemText(IDC_STEREO_VALUE) == "100%");
	Click(IDC_APPLY);
	CHECK(config["ZXTune/StereoSeparation"] == "100");
	printf("apply: ABC %.4f, mono %.4f, ABC %.4f\n", stereo, mono, restored);
	plugin->Close();
	DestroyWindow(host);
	ProcessMessages();
}

int main(int argc, char* argv[])
{
	if(argc < 3)
		return 2;
	LoadConfig();
	func_registry.GetString = &ConfigGetString;
	func_registry.GetInt = &ConfigGetInt;
	func_registry.Set = &ConfigSet;
	func_registry.SetString = &ConfigSetString;
	func_registry.SetInt = &ConfigSetInt;
	func_in.SetLength = &SetLength;
	func_in.UpdateTitle = &UpdateTitle;
	func_misc.GetVersion = &GetVersion_;
	func_misc.Alloc = &Alloc;
	func_misc.Free = &Free;
	func_misc.FormatInfoText = &FormatInfoText;
	func_file.Open = &Open;
	func_file.Close = &Close;
	func_file.GetType = &GetType;
	func_file.GetSize = &GetSize;
	func_file.GetFilename = &GetFilename;
	func_file.Read = &Read;
	func_file.Seek = &Seek;

	HMODULE dll = LoadLibraryA(argv[1]);
	if(!dll)
	{
		printf("Unable to load %s, error %u\n", argv[1], (unsigned)GetLastError());
		return 2;
	}
	typedef XMPIN* (WINAPI *GetInterfaceFunc)(DWORD face, InterfaceProc faceproc);
	const GetInterfaceFunc get_interface = (GetInterfaceFunc)GetProcAddress(dll, "XMPIN_GetInterface");
	XMPIN* plugin = get_interface ? get_interface(XMPIN_FACE, &GetFace) : NULL;
	if(!plugin)
	{
		printf("Unable to get plugin interface\n");
		return 2;
	}
	printf("%s: %s: %s\n", plugin->name, plugin->exts, plugin->exts + strlen(plugin->exts) + 1);

	if(!strcmp(argv[2], "options") && argc > 3)
	{
		TestOptions(dll, plugin, argv[3]);
		SaveConfig();
		printf("%d failures\n", failures);
		return failures ? 1 : 0;
	}

	if(!strcmp(argv[2], "apply") && argc > 3)
	{
		TestApply(dll, plugin, argv[3]);
		printf("%d failures\n", failures);
		return failures ? 1 : 0;
	}

	const int min_played = atoi(argv[2]);
	int played = 0;
	for(int i = 3; i < argc; ++i)
	{
		played += Test(plugin, argv[i]);
		fflush(stdout);
	}
	CHECK(!allocated);
	printf("%d files, %d played, %d failures\n", argc - 3, played, failures);
	return failures || played < min_played ? 1 : 0;
}
