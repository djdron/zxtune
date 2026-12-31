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
#include "xmp_options.h"
#include "xmp_options_page.h"
#include "resource.h"

#include <zxtune_plugin/zxtune_options.h>

#include <core/core_parameters.h>
#include <core/plugins/player_plugin.h>
#include <core/plugins_parameters.h>
#include <sound/sound_parameters.h>
#include <make_ptr.h>

#include <algorithm>
#include <atomic>
#include <cassert>
#include <set>

// no "using namespace" here: SID conflicts with the type from Windows SDK
namespace Core = Parameters::ZXTune::Core;
namespace Output = Parameters::ZXTune::Sound;

static const char* config_section = "ZXTune";
static const char* config_disabled_formats = "DisabledFormats";

static XMPFUNC_REGISTRY* xmpfreg = NULL;
static std::set<std::string> disabled_formats;
static std::atomic<unsigned> options_version(0);

unsigned OptionsVersion() { return options_version; }

// The same options as in foo_input_zxtune
std::vector<Option>& Options()
{
	static std::vector<Option> options =
	{
		{ IDC_DURATION, Option::NUMBER, "DefaultDuration", Core::Plugins::DEFAULT_DURATION_DEFAULT, 1, 3600 },
		{ IDC_SILENCE, Option::NUMBER, "SilenceLimit", Output::SILENCE_LIMIT_DEFAULT, 0, 600 },
		{ IDC_FADEIN, Option::NUMBER, "FadeIn", Output::FADEIN_DEFAULT, 0, 60 },
		{ IDC_FADEOUT, Option::NUMBER, "FadeOut", Output::FADEOUT_DEFAULT, 0, 60 },
		{ IDC_INTERPOLATION, Option::CHECKBOX, "Interpolation", Core::DAC::INTERPOLATION_DEFAULT, 0, 1 },
		{ IDC_STEREO_SEPARATION, Option::SLIDER, "StereoSeparation", 100, 0, 100 },
		{ IDC_AYM_CLOCK, Option::NUMBER_LIST, "AYM.ClockRate", Core::AYM::CLOCKRATE_DEFAULT, 0, Core::AYM::CLOCKRATE_MAX,
			{ { 1750000, "Pentagon" }, { 1773400, "ZX Spectrum" }, { 2000000, "Atari ST" }, { 1000000, "Amstrad CPC" }, { 3500000, "Taganrog" }, { 0, "Custom" } } },
		{ IDC_AYM_CUSTOM_CLOCK, Option::NUMBER, "AYM.CustomClockRate", Core::AYM::CLOCKRATE_DEFAULT, Core::AYM::CLOCKRATE_MIN, Core::AYM::CLOCKRATE_MAX },
		{ IDC_AYM_TYPE, Option::LIST, "AYM.Type", Core::AYM::TYPE_DEFAULT, 0, Core::AYM::TYPE_YM,
			{ { Core::AYM::TYPE_AY, "AY" }, { Core::AYM::TYPE_YM, "YM" } } },
		{ IDC_AYM_LAYOUT, Option::LIST, "AYM.Layout", Core::AYM::LAYOUT_DEFAULT, 0, Core::AYM::LAYOUT_MONO,
			{ { Core::AYM::LAYOUT_ABC, "ABC" }, { Core::AYM::LAYOUT_ACB, "ACB" }, { Core::AYM::LAYOUT_BAC, "BAC" }, { Core::AYM::LAYOUT_BCA, "BCA" },
			{ Core::AYM::LAYOUT_CAB, "CAB" }, { Core::AYM::LAYOUT_CBA, "CBA" }, { Core::AYM::LAYOUT_MONO, "Mono" } } },
		{ IDC_AYM_INTERPOLATION, Option::LIST, "AYM.Interpolation", Core::AYM::INTERPOLATION_DEFAULT, 0, Core::AYM::INTERPOLATION_HQ,
			{ { Core::AYM::INTERPOLATION_NONE, "None" }, { Core::AYM::INTERPOLATION_LQ, "Fast" }, { Core::AYM::INTERPOLATION_HQ, "High quality" } } },
		{ IDC_SID_FILTER, Option::CHECKBOX, "SID.Filter", Core::SID::FILTER_DEFAULT, 0, 1 },
		{ IDC_SID_INTERPOLATION, Option::LIST, "SID.Interpolation", Core::SID::INTERPOLATION_DEFAULT, 0, Core::SID::INTERPOLATION_HQ,
			{ { Core::SID::INTERPOLATION_NONE, "None" }, { Core::SID::INTERPOLATION_LQ, "Fast" }, { Core::SID::INTERPOLATION_HQ, "High quality" } } },
		{ IDC_SAA_CLOCK, Option::NUMBER, "SAA.ClockRate", Core::SAA::CLOCKRATE_DEFAULT, Core::SAA::CLOCKRATE_MIN, Core::SAA::CLOCKRATE_MAX },
		{ IDC_SAA_INTERPOLATION, Option::LIST, "SAA.Interpolation", Core::SAA::INTERPOLATION_DEFAULT, 0, Core::SAA::INTERPOLATION_HQ,
			{ { Core::SAA::INTERPOLATION_NONE, "None" }, { Core::SAA::INTERPOLATION_LQ, "Fast" }, { Core::SAA::INTERPOLATION_HQ, "High quality" } } },
	};
	return options;
}

static int OptionValueOf(int control_id)
{
	for(const auto& o : Options())
	{
		if(o.control_id == control_id)
			return o.value;
	}
	assert(!"unknown option");
	return 0;
}

// Several formats can have the same ID (e.g. PSM), so use description too
static std::string FormatHash(const std::string& id, const std::string& description)
{
	unsigned hash = 2166136261u;
	for(const char c : id + "\n" + description)
		hash = (hash ^ (unsigned char)c)*16777619u;
	char res[9];
	sprintf(res, "%08x", hash);
	return res;
}

static std::string FormatHash(const ZXTune::PlayerPlugin& plugin)
{
	return FormatHash(std::string(plugin.Id()), std::string(plugin.Description()));
}

static bool IsValid(const Option& o, int value)
{
	return o.values.empty() ? value >= o.min && value <= o.max
		: std::any_of(o.values.begin(), o.values.end(), [value](const OptionValue& v) { return v.value == value; });
}

void LoadOptions(XMPFUNC_REGISTRY* registry)
{
	xmpfreg = registry;
	for(auto& o : Options())
	{
		int value = 0;
		o.value = xmpfreg && xmpfreg->GetInt(config_section, o.key, &value) && IsValid(o, value) ? value : o.def;
	}
	disabled_formats.clear();
	const DWORD size = xmpfreg ? xmpfreg->GetString(config_section, config_disabled_formats, NULL, 0) : 0;
	if(!size)
		return;
	// XMPlay returns the size without the terminating zero, but needs a place for it
	std::vector<char> buf(size + 2);
	xmpfreg->GetString(config_section, config_disabled_formats, buf.data(), size + 1);
	const std::string hashes(buf.data());
	for(size_t pos = 0; pos < hashes.length(); pos += 9)
		disabled_formats.insert(hashes.substr(pos, 8));
}

void SaveOptions()
{
	++options_version; // values are already changed by the page
	disabled_formats.clear();
	std::string hashes;
	for(const auto& f : Formats())
	{
		if(f.enabled)
			continue;
		const auto hash = FormatHash(f.id, f.description);
		if(disabled_formats.insert(hash).second)
			hashes += (hashes.empty() ? "" : " ") + hash;
	}
	if(!xmpfreg)
		return;
	for(const auto& o : Options())
		xmpfreg->SetInt(config_section, o.key, &o.value);
	if(hashes.empty())
		xmpfreg->Set(config_section, config_disabled_formats, NULL, 0);
	else
		xmpfreg->SetString(config_section, config_disabled_formats, hashes.c_str());
}

namespace ZXTune
{

const std::vector<PlayerPlugin::Ptr>& PlayerPlugins();

bool PlayerPluginEnabled(const PlayerPlugin::Ptr& plugin)
{
	return !disabled_formats.count(FormatHash(*plugin));
}

}
//namespace ZXTune

std::vector<Format>& Formats()
{
	static std::vector<Format> formats = []()
	{
		ZXTune::PlayerPlugin::Enumerate(); // gather all plugins if not gathered yet
		std::vector<Format> res;
		for(const auto& p : ZXTune::PlayerPlugins())
			res.push_back({ std::string(p->Id()), std::string(p->Description()), ZXTune::PlayerPluginEnabled(p) });
		return res;
	}();
	return formats;
}

namespace
{

// Always returns current values of options
class OptionsAccessor : public Parameters::Accessor
{
public:
	uint_t Version() const override { return 1; }
	std::optional<Parameters::IntType> FindInteger(Parameters::Identifier name) const override
	{
		if(name == Core::Plugins::DEFAULT_DURATION)
			return OptionValueOf(IDC_DURATION);
		return {};
	}
	std::optional<Parameters::StringType> FindString(Parameters::Identifier) const override { return {}; }
	Binary::Data::Ptr FindData(Parameters::Identifier) const override { return {}; }
	void Process(Parameters::Visitor& visitor) const override { ZXTune::GetPlaybackOptions(visitor); }
};

}
//namespace

namespace ZXTune
{

Parameters::Accessor::Ptr CreateOptionsAccessor()
{
	return MakePtr<OptionsAccessor>();
}

void GetPlaybackOptions(Parameters::Visitor& visitor)
{
	const auto Set = [&visitor](Parameters::Identifier name, int control_id) { visitor.SetValue(name, Parameters::IntType(OptionValueOf(control_id))); };
	Set(Core::Plugins::DEFAULT_DURATION, IDC_DURATION);
	Set(Output::SILENCE_LIMIT, IDC_SILENCE);
	Set(Output::FADEIN, IDC_FADEIN);
	Set(Output::FADEOUT, IDC_FADEOUT);
	Set(Core::DAC::INTERPOLATION, IDC_INTERPOLATION);
	Set(Core::AYM::CLOCKRATE, OptionValueOf(IDC_AYM_CLOCK) ? IDC_AYM_CLOCK : IDC_AYM_CUSTOM_CLOCK);
	Set(Core::AYM::TYPE, IDC_AYM_TYPE);
	Set(Core::AYM::LAYOUT, IDC_AYM_LAYOUT);
	Set(Core::AYM::INTERPOLATION, IDC_AYM_INTERPOLATION);
	Set(Core::SID::FILTER, IDC_SID_FILTER);
	Set(Core::SID::INTERPOLATION, IDC_SID_INTERPOLATION);
	Set(Core::SAA::CLOCKRATE, IDC_SAA_CLOCK);
	Set(Core::SAA::INTERPOLATION, IDC_SAA_INTERPOLATION);
}

int GetStereoSeparation()
{
	return OptionValueOf(IDC_STEREO_SEPARATION);
}

}
//namespace ZXTune
