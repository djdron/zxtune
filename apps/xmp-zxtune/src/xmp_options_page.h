#pragma once

#include <windows.h>
#include <string>
#include <vector>

// Options page shown in XMPlay options, doesn't depend on ZXTune

struct OptionValue
{
	int value;
	const char* name; // for numbers: comment, or the only text if the number is 0
};

struct Option
{
	enum Type { CHECKBOX, NUMBER, LIST, NUMBER_LIST, SLIDER };
	int control_id;
	Type type;
	const char* key; // in the config
	int def, min, max;
	std::vector<OptionValue> values;
	int value;
};

struct Format
{
	std::string id;
	std::string description;
	bool enabled;
};

// Should be implemented by the plugin
std::vector<Option>& Options();
std::vector<Format>& Formats();
void SaveOptions();

INT_PTR CALLBACK OptionsPageProc(HWND wnd, UINT msg, WPARAM w, LPARAM l);
