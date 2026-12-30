/*
ZXTune foobar2000 decoder component by djdron (C) 2013 - 2026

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

#define UNICODE
#include <SDK/foobar2000.h>
#undef UNICODE
#undef min

#include <zxtune_plugin/zxtune_options.h>

#include <core/core_parameters.h>
#include <core/plugins_parameters.h>
#include <sound/sound_parameters.h>
#include <make_ptr.h>

// Options tree in Preferences / Advanced / Decoding / ZXTune

// no "using namespace" here: SID conflicts with the type from Windows SDK
namespace Core = Parameters::ZXTune::Core;
namespace Sound = Parameters::ZXTune::Sound;

// All the options are applied when playback starts
static const t_uint32 restart = preferences_state::needs_restart_playback;

static const GUID guid_zxtune = { 0xc72d643d, 0xfd51, 0x440b, { 0x89, 0x56, 0x77, 0x21, 0x99, 0x42, 0x13, 0x8e } };
static advconfig_branch_factory branch_zxtune("ZXTune", guid_zxtune, advconfig_entry::guid_branch_decoding, 0);

static const GUID guid_duration = { 0x9b8e873b, 0x6d6d, 0x4182, { 0xa6, 0x6a, 0xd8, 0xf2, 0x51, 0xe8, 0xad, 0x37 } };
static advconfig_integer_factory cfg_duration("Default track duration, if unknown (seconds)", "foo_input_zxtune.default_duration", guid_duration, guid_zxtune, 0, Core::Plugins::DEFAULT_DURATION_DEFAULT, 1, 3600, restart);

static const GUID guid_silence = { 0x52371344, 0x37dd, 0x4aa9, { 0x8a, 0xb8, 0xdf, 0xec, 0xdf, 0x14, 0x86, 0x6d } };
static advconfig_integer_factory cfg_silence("Stop track after silence (seconds, 0 = off)", "foo_input_zxtune.silence_limit", guid_silence, guid_zxtune, 1, Sound::SILENCE_LIMIT_DEFAULT, 0, 600, restart);

static const GUID guid_fadein = { 0xdf4c1dfa, 0xb134, 0x4482, { 0x93, 0xc9, 0x79, 0xfc, 0x39, 0x72, 0x74, 0x90 } };
static advconfig_integer_factory cfg_fadein("Fade in (seconds)", "foo_input_zxtune.fade_in", guid_fadein, guid_zxtune, 2, Sound::FADEIN_DEFAULT, 0, 60, restart);

static const GUID guid_fadeout = { 0xfc632920, 0xf88b, 0x4628, { 0x8e, 0xd3, 0x50, 0xea, 0xd3, 0xf5, 0x7b, 0x6f } };
static advconfig_integer_factory cfg_fadeout("Fade out (seconds)", "foo_input_zxtune.fade_out", guid_fadeout, guid_zxtune, 3, Sound::FADEOUT_DEFAULT, 0, 60, restart);

static const GUID guid_interpolation = { 0xf6b10e60, 0x420e, 0x4f28, { 0x92, 0xca, 0x12, 0x9a, 0xb9, 0xe3, 0xb9, 0xab } };
static advconfig_checkbox_factory cfg_interpolation("High quality sample interpolation (MOD, S3M, XM, IT and other digital music)", "foo_input_zxtune.sample_interpolation", guid_interpolation, guid_zxtune, 4, Core::DAC::INTERPOLATION_DEFAULT != Core::DAC::INTERPOLATION_NO, restart);

static const GUID guid_stereo_separation = { 0xa0d929da, 0x5242, 0x4af4, { 0xa0, 0xf6, 0xbd, 0xb5, 0xc9, 0x9e, 0xa7, 0x1f } };
static advconfig_integer_factory cfg_stereo_separation("Stereo separation (%, 100 = original sound, 0 = mono)", "foo_input_zxtune.stereo_separation", guid_stereo_separation, guid_zxtune, 4.5, 100, 0, 100, restart);

static const GUID guid_aym = { 0x26c74acd, 0x0467, 0x42d3, { 0xb2, 0x47, 0x65, 0x15, 0xa5, 0x32, 0xbb, 0x70 } };
static advconfig_branch_factory branch_aym("AY/YM", guid_aym, guid_zxtune, 5);

static const GUID guid_aym_clock = { 0x0158a710, 0xfe2a, 0x4346, { 0xaa, 0xc5, 0xca, 0xb9, 0x8a, 0x36, 0x9a, 0x8e } };
static advconfig_branch_factory branch_aym_clock("Clock rate", guid_aym_clock, guid_aym, 0);

static const GUID guid_aym_clock_pentagon = { 0xe74f45b4, 0x3d4f, 0x467d, { 0xbc, 0x87, 0xec, 0xb1, 0xb1, 0x7f, 0x86, 0xeb } };
static advconfig_radio_factory cfg_aym_clock_pentagon("Pentagon (1.75 MHz)", "foo_input_zxtune.aym.clock_rate.pentagon", guid_aym_clock_pentagon, guid_aym_clock, 0, 1750000 == Core::AYM::CLOCKRATE_DEFAULT, restart);

static const GUID guid_aym_clock_spectrum = { 0xc85734a3, 0x9071, 0x4bab, { 0xb2, 0xd0, 0x0b, 0x9e, 0xec, 0x6f, 0x11, 0x88 } };
static advconfig_radio_factory cfg_aym_clock_spectrum("ZX Spectrum (1.7734 MHz)", "foo_input_zxtune.aym.clock_rate.spectrum", guid_aym_clock_spectrum, guid_aym_clock, 1, 1773400 == Core::AYM::CLOCKRATE_DEFAULT, restart);

static const GUID guid_aym_clock_atari_st = { 0xad05f8fa, 0xe5ba, 0x4bad, { 0x93, 0xbb, 0x5a, 0xcb, 0xc0, 0x31, 0x36, 0x27 } };
static advconfig_radio_factory cfg_aym_clock_atari_st("Atari ST (2 MHz)", "foo_input_zxtune.aym.clock_rate.atari_st", guid_aym_clock_atari_st, guid_aym_clock, 2, 2000000 == Core::AYM::CLOCKRATE_DEFAULT, restart);

static const GUID guid_aym_clock_cpc = { 0xb2b6412a, 0x684f, 0x47da, { 0xb3, 0x5f, 0x11, 0xe9, 0x1a, 0xce, 0x4c, 0x60 } };
static advconfig_radio_factory cfg_aym_clock_cpc("Amstrad CPC (1 MHz)", "foo_input_zxtune.aym.clock_rate.cpc", guid_aym_clock_cpc, guid_aym_clock, 3, 1000000 == Core::AYM::CLOCKRATE_DEFAULT, restart);

static const GUID guid_aym_clock_taganrog = { 0x838e8fd1, 0xad26, 0x4e75, { 0x95, 0x64, 0xbf, 0x68, 0xba, 0x2b, 0x6c, 0x2f } };
static advconfig_radio_factory cfg_aym_clock_taganrog("Taganrog (3.5 MHz)", "foo_input_zxtune.aym.clock_rate.taganrog", guid_aym_clock_taganrog, guid_aym_clock, 4, 3500000 == Core::AYM::CLOCKRATE_DEFAULT, restart);

static const GUID guid_aym_clock_custom = { 0x8e71a265, 0x137c, 0x4c83, { 0x82, 0xb9, 0x39, 0xbd, 0xa2, 0x35, 0x8d, 0xe8 } };
static advconfig_radio_factory cfg_aym_clock_custom("Custom", "foo_input_zxtune.aym.clock_rate.custom", guid_aym_clock_custom, guid_aym_clock, 5, false, restart);

static const GUID guid_aym_clock_value = { 0x5b28f6d7, 0x435f, 0x44e7, { 0x82, 0xd4, 0x88, 0x96, 0x7b, 0xb5, 0x4b, 0xac } };
static advconfig_integer_factory cfg_aym_clock_value("Custom value (Hz)", "foo_input_zxtune.aym.clock_rate.custom_value", guid_aym_clock_value, guid_aym_clock, 6, Core::AYM::CLOCKRATE_DEFAULT, Core::AYM::CLOCKRATE_MIN, Core::AYM::CLOCKRATE_MAX, restart);

static Parameters::IntType Get_aym_clock()
{
	if(cfg_aym_clock_pentagon.get())
		return 1750000;
	if(cfg_aym_clock_spectrum.get())
		return 1773400;
	if(cfg_aym_clock_atari_st.get())
		return 2000000;
	if(cfg_aym_clock_cpc.get())
		return 1000000;
	if(cfg_aym_clock_taganrog.get())
		return 3500000;
	if(cfg_aym_clock_custom.get())
		return cfg_aym_clock_value.get();
	return Core::AYM::CLOCKRATE_DEFAULT;
}

static const GUID guid_aym_type = { 0x25a17609, 0xd3e7, 0x46d9, { 0xa5, 0xfc, 0x52, 0x00, 0x97, 0x3a, 0x3a, 0x61 } };
static advconfig_branch_factory branch_aym_type("Chip type", guid_aym_type, guid_aym, 1);

static const GUID guid_aym_type_ay = { 0xc317fda1, 0x6279, 0x4346, { 0x86, 0x34, 0xc3, 0x06, 0xdf, 0xd6, 0xf6, 0x44 } };
static advconfig_radio_factory cfg_aym_type_ay("AY", "foo_input_zxtune.aym.type.ay", guid_aym_type_ay, guid_aym_type, 0, Core::AYM::TYPE_AY == Core::AYM::TYPE_DEFAULT, restart);

static const GUID guid_aym_type_ym = { 0xcfe4038e, 0xf434, 0x4bb4, { 0x95, 0x6a, 0x0f, 0x59, 0xcb, 0xd2, 0x71, 0x36 } };
static advconfig_radio_factory cfg_aym_type_ym("YM", "foo_input_zxtune.aym.type.ym", guid_aym_type_ym, guid_aym_type, 1, Core::AYM::TYPE_YM == Core::AYM::TYPE_DEFAULT, restart);

static Parameters::IntType Get_aym_type()
{
	if(cfg_aym_type_ay.get())
		return Core::AYM::TYPE_AY;
	if(cfg_aym_type_ym.get())
		return Core::AYM::TYPE_YM;
	return Core::AYM::TYPE_DEFAULT;
}

static const GUID guid_aym_layout = { 0xf689f76d, 0x4efb, 0x4fb1, { 0xb2, 0xa7, 0x9a, 0x01, 0x7e, 0x9e, 0xbe, 0x06 } };
static advconfig_branch_factory branch_aym_layout("Channels layout", guid_aym_layout, guid_aym, 2);

static const GUID guid_aym_layout_abc = { 0xbaaa02a6, 0xa764, 0x4585, { 0xb5, 0xc0, 0x27, 0x13, 0x59, 0xe5, 0xaa, 0x75 } };
static advconfig_radio_factory cfg_aym_layout_abc("ABC", "foo_input_zxtune.aym.layout.abc", guid_aym_layout_abc, guid_aym_layout, 0, Core::AYM::LAYOUT_ABC == Core::AYM::LAYOUT_DEFAULT, restart);

static const GUID guid_aym_layout_acb = { 0x92137e35, 0x2960, 0x4221, { 0x90, 0xfd, 0xf5, 0x81, 0x92, 0xfb, 0xd0, 0x7c } };
static advconfig_radio_factory cfg_aym_layout_acb("ACB", "foo_input_zxtune.aym.layout.acb", guid_aym_layout_acb, guid_aym_layout, 1, Core::AYM::LAYOUT_ACB == Core::AYM::LAYOUT_DEFAULT, restart);

static const GUID guid_aym_layout_bac = { 0x7b69826d, 0xd957, 0x4333, { 0xaa, 0x87, 0x07, 0x42, 0x3b, 0x45, 0x90, 0x06 } };
static advconfig_radio_factory cfg_aym_layout_bac("BAC", "foo_input_zxtune.aym.layout.bac", guid_aym_layout_bac, guid_aym_layout, 2, Core::AYM::LAYOUT_BAC == Core::AYM::LAYOUT_DEFAULT, restart);

static const GUID guid_aym_layout_bca = { 0x5a499ae3, 0x1cfc, 0x40f6, { 0x97, 0x18, 0x27, 0xdd, 0x20, 0x98, 0x8c, 0x13 } };
static advconfig_radio_factory cfg_aym_layout_bca("BCA", "foo_input_zxtune.aym.layout.bca", guid_aym_layout_bca, guid_aym_layout, 3, Core::AYM::LAYOUT_BCA == Core::AYM::LAYOUT_DEFAULT, restart);

static const GUID guid_aym_layout_cab = { 0x654c1d44, 0x25f5, 0x479f, { 0xac, 0xfb, 0xdf, 0x05, 0xc6, 0xa1, 0x68, 0xcb } };
static advconfig_radio_factory cfg_aym_layout_cab("CAB", "foo_input_zxtune.aym.layout.cab", guid_aym_layout_cab, guid_aym_layout, 4, Core::AYM::LAYOUT_CAB == Core::AYM::LAYOUT_DEFAULT, restart);

static const GUID guid_aym_layout_cba = { 0x762eb894, 0x1c40, 0x4a43, { 0xbc, 0xe1, 0x0b, 0xd2, 0xe0, 0xa2, 0x34, 0x1e } };
static advconfig_radio_factory cfg_aym_layout_cba("CBA", "foo_input_zxtune.aym.layout.cba", guid_aym_layout_cba, guid_aym_layout, 5, Core::AYM::LAYOUT_CBA == Core::AYM::LAYOUT_DEFAULT, restart);

static const GUID guid_aym_layout_mono = { 0xd7f960bf, 0x1bf2, 0x4743, { 0x94, 0x45, 0xad, 0x53, 0xfd, 0x49, 0x78, 0xec } };
static advconfig_radio_factory cfg_aym_layout_mono("Mono", "foo_input_zxtune.aym.layout.mono", guid_aym_layout_mono, guid_aym_layout, 6, Core::AYM::LAYOUT_MONO == Core::AYM::LAYOUT_DEFAULT, restart);

static Parameters::IntType Get_aym_layout()
{
	if(cfg_aym_layout_abc.get())
		return Core::AYM::LAYOUT_ABC;
	if(cfg_aym_layout_acb.get())
		return Core::AYM::LAYOUT_ACB;
	if(cfg_aym_layout_bac.get())
		return Core::AYM::LAYOUT_BAC;
	if(cfg_aym_layout_bca.get())
		return Core::AYM::LAYOUT_BCA;
	if(cfg_aym_layout_cab.get())
		return Core::AYM::LAYOUT_CAB;
	if(cfg_aym_layout_cba.get())
		return Core::AYM::LAYOUT_CBA;
	if(cfg_aym_layout_mono.get())
		return Core::AYM::LAYOUT_MONO;
	return Core::AYM::LAYOUT_DEFAULT;
}

static const GUID guid_aym_interp = { 0xb7b05aea, 0x0fe6, 0x441f, { 0x97, 0x82, 0x87, 0x51, 0xcd, 0x64, 0x61, 0xed } };
static advconfig_branch_factory branch_aym_interp("Interpolation", guid_aym_interp, guid_aym, 3);

static const GUID guid_aym_interp_none = { 0x418df3cd, 0x5bd3, 0x46bf, { 0x85, 0xb1, 0xbc, 0x17, 0xa7, 0xc5, 0x63, 0xa0 } };
static advconfig_radio_factory cfg_aym_interp_none("None", "foo_input_zxtune.aym.interpolation.none", guid_aym_interp_none, guid_aym_interp, 0, Core::AYM::INTERPOLATION_NONE == Core::AYM::INTERPOLATION_DEFAULT, restart);

static const GUID guid_aym_interp_fast = { 0xbd94f52b, 0xbb71, 0x4753, { 0x80, 0x4f, 0x2d, 0x51, 0xd2, 0xcf, 0x64, 0xed } };
static advconfig_radio_factory cfg_aym_interp_fast("Fast", "foo_input_zxtune.aym.interpolation.fast", guid_aym_interp_fast, guid_aym_interp, 1, Core::AYM::INTERPOLATION_LQ == Core::AYM::INTERPOLATION_DEFAULT, restart);

static const GUID guid_aym_interp_high = { 0x4564a0ca, 0x7846, 0x4ac7, { 0xbd, 0xcc, 0xc6, 0x46, 0xdb, 0x8b, 0xe0, 0xbc } };
static advconfig_radio_factory cfg_aym_interp_high("High quality", "foo_input_zxtune.aym.interpolation.high", guid_aym_interp_high, guid_aym_interp, 2, Core::AYM::INTERPOLATION_HQ == Core::AYM::INTERPOLATION_DEFAULT, restart);

static Parameters::IntType Get_aym_interp()
{
	if(cfg_aym_interp_none.get())
		return Core::AYM::INTERPOLATION_NONE;
	if(cfg_aym_interp_fast.get())
		return Core::AYM::INTERPOLATION_LQ;
	if(cfg_aym_interp_high.get())
		return Core::AYM::INTERPOLATION_HQ;
	return Core::AYM::INTERPOLATION_DEFAULT;
}

static const GUID guid_sid = { 0x3b056bcd, 0xbf71, 0x48f2, { 0xb9, 0x2e, 0x61, 0xcd, 0xaf, 0x96, 0x98, 0xee } };
static advconfig_branch_factory branch_sid("SID", guid_sid, guid_zxtune, 6);

static const GUID guid_sid_filter = { 0x87fc4fbc, 0x8a39, 0x4356, { 0x9f, 0x14, 0x0a, 0x55, 0x5b, 0xb0, 0xd5, 0xb9 } };
static advconfig_checkbox_factory cfg_sid_filter("Filter emulation", "foo_input_zxtune.sid.filter", guid_sid_filter, guid_sid, 0, Core::SID::FILTER_DEFAULT != Core::SID::FILTER_DISABLED, restart);

static const GUID guid_sid_interp = { 0xab065b1a, 0x8be7, 0x4def, { 0x96, 0xbf, 0x9b, 0xbf, 0xd8, 0x9b, 0x68, 0x96 } };
static advconfig_branch_factory branch_sid_interp("Interpolation", guid_sid_interp, guid_sid, 1);

static const GUID guid_sid_interp_none = { 0x5eb79234, 0xf775, 0x47c5, { 0xb4, 0xdf, 0x84, 0x12, 0x74, 0x7f, 0x5a, 0x18 } };
static advconfig_radio_factory cfg_sid_interp_none("None", "foo_input_zxtune.sid.interpolation.none", guid_sid_interp_none, guid_sid_interp, 0, Core::SID::INTERPOLATION_NONE == Core::SID::INTERPOLATION_DEFAULT, restart);

static const GUID guid_sid_interp_fast = { 0x68b4d5d8, 0xbb23, 0x448a, { 0x80, 0x09, 0x55, 0x78, 0x1e, 0x21, 0x3e, 0x46 } };
static advconfig_radio_factory cfg_sid_interp_fast("Fast", "foo_input_zxtune.sid.interpolation.fast", guid_sid_interp_fast, guid_sid_interp, 1, Core::SID::INTERPOLATION_LQ == Core::SID::INTERPOLATION_DEFAULT, restart);

static const GUID guid_sid_interp_high = { 0x129b1b47, 0x7431, 0x4931, { 0xaa, 0x01, 0xb2, 0x01, 0xf0, 0xdd, 0xe5, 0xe7 } };
static advconfig_radio_factory cfg_sid_interp_high("High quality", "foo_input_zxtune.sid.interpolation.high", guid_sid_interp_high, guid_sid_interp, 2, Core::SID::INTERPOLATION_HQ == Core::SID::INTERPOLATION_DEFAULT, restart);

static Parameters::IntType Get_sid_interp()
{
	if(cfg_sid_interp_none.get())
		return Core::SID::INTERPOLATION_NONE;
	if(cfg_sid_interp_fast.get())
		return Core::SID::INTERPOLATION_LQ;
	if(cfg_sid_interp_high.get())
		return Core::SID::INTERPOLATION_HQ;
	return Core::SID::INTERPOLATION_DEFAULT;
}

static const GUID guid_saa = { 0x417d2572, 0x8536, 0x4773, { 0x87, 0x45, 0xd2, 0x4b, 0xeb, 0x89, 0xbe, 0x57 } };
static advconfig_branch_factory branch_saa("SAA1099", guid_saa, guid_zxtune, 7);

static const GUID guid_saa_clock = { 0x4dd62391, 0xdcf3, 0x4ee8, { 0xa3, 0x5c, 0xad, 0xf1, 0xbb, 0xd9, 0x51, 0xdc } };
static advconfig_integer_factory cfg_saa_clock("Clock rate (Hz)", "foo_input_zxtune.saa.clock_rate", guid_saa_clock, guid_saa, 0, Core::SAA::CLOCKRATE_DEFAULT, Core::SAA::CLOCKRATE_MIN, Core::SAA::CLOCKRATE_MAX, restart);

static const GUID guid_saa_interp = { 0xb68ac5c0, 0xecab, 0x4588, { 0x97, 0xa8, 0x48, 0xef, 0x77, 0x1b, 0x3c, 0x12 } };
static advconfig_branch_factory branch_saa_interp("Interpolation", guid_saa_interp, guid_saa, 1);

static const GUID guid_saa_interp_none = { 0xe4c9c506, 0xaca9, 0x4c89, { 0x83, 0x2a, 0xfd, 0x95, 0x29, 0x20, 0x43, 0xbd } };
static advconfig_radio_factory cfg_saa_interp_none("None", "foo_input_zxtune.saa.interpolation.none", guid_saa_interp_none, guid_saa_interp, 0, Core::SAA::INTERPOLATION_NONE == Core::SAA::INTERPOLATION_DEFAULT, restart);

static const GUID guid_saa_interp_fast = { 0xb3550c65, 0x8c3f, 0x4d51, { 0x91, 0xf0, 0xf1, 0xeb, 0x53, 0xd3, 0x89, 0x69 } };
static advconfig_radio_factory cfg_saa_interp_fast("Fast", "foo_input_zxtune.saa.interpolation.fast", guid_saa_interp_fast, guid_saa_interp, 1, Core::SAA::INTERPOLATION_LQ == Core::SAA::INTERPOLATION_DEFAULT, restart);

static const GUID guid_saa_interp_high = { 0x35c96042, 0x3d5d, 0x4825, { 0x88, 0x30, 0xc9, 0x16, 0x0c, 0x05, 0xdf, 0x31 } };
static advconfig_radio_factory cfg_saa_interp_high("High quality", "foo_input_zxtune.saa.interpolation.high", guid_saa_interp_high, guid_saa_interp, 2, Core::SAA::INTERPOLATION_HQ == Core::SAA::INTERPOLATION_DEFAULT, restart);

static Parameters::IntType Get_saa_interp()
{
	if(cfg_saa_interp_none.get())
		return Core::SAA::INTERPOLATION_NONE;
	if(cfg_saa_interp_fast.get())
		return Core::SAA::INTERPOLATION_LQ;
	if(cfg_saa_interp_high.get())
		return Core::SAA::INTERPOLATION_HQ;
	return Core::SAA::INTERPOLATION_DEFAULT;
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
			return cfg_duration.get();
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
	const auto Set = [&visitor](Parameters::Identifier name, Parameters::IntType value) { visitor.SetValue(name, value); };
	Set(Core::Plugins::DEFAULT_DURATION, cfg_duration.get());
	Set(Sound::SILENCE_LIMIT, cfg_silence.get());
	Set(Sound::FADEIN, cfg_fadein.get());
	Set(Sound::FADEOUT, cfg_fadeout.get());
	Set(Core::DAC::INTERPOLATION, cfg_interpolation.get() ? Core::DAC::INTERPOLATION_YES : Core::DAC::INTERPOLATION_NO);
	Set(Core::AYM::CLOCKRATE, Get_aym_clock());
	Set(Core::AYM::TYPE, Get_aym_type());
	Set(Core::AYM::LAYOUT, Get_aym_layout());
	Set(Core::AYM::INTERPOLATION, Get_aym_interp());
	Set(Core::SID::FILTER, cfg_sid_filter.get() ? Core::SID::FILTER_ENABLED : Core::SID::FILTER_DISABLED);
	Set(Core::SID::INTERPOLATION, Get_sid_interp());
	Set(Core::SAA::CLOCKRATE, cfg_saa_clock.get());
	Set(Core::SAA::INTERPOLATION, Get_saa_interp());
}

int GetStereoSeparation()
{
	return int(cfg_stereo_separation.get());
}

}
//namespace ZXTune
