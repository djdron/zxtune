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

#include <error.h>
#include <zxtune_plugin/zxtune_player.h>
#include <zxtune_plugin/zxtune_file_types.h>
#include <zxtune_plugin/zxtune_tags.h>

//library includes
#include <binary/container_factories.h>
#include <core/module_detect.h>
#include <core/additional_files_resolve.h>
#include <core/plugins/player_plugin.h>
#include <module/attributes.h>
#include <sound/sound_parameters.h>

#include <algorithm>

#include "files_cache.h"

namespace ZXTune
{
const std::vector<PlayerPlugin::Ptr>& PlayerPlugins();
}
//namespace ZXTune

// Declaration of your component's version information
// Since foobar2000 v1.0 having at least one of these in your DLL is mandatory to let the troubleshooter tell different versions of your component apart.
// Note that it is possible to declare multiple components within one DLL, but it's strongly recommended to keep only one declaration per DLL.
// As for 1.1, the version numbers are used by the component update finder to find updates; for that to work, you must have ONLY ONE declaration per DLL. If there are multiple declarations, the component is assumed to be outdated and a version number of "0" is assumed, to overwrite the component with whatever is currently on the site assuming that it comes with proper version numbers.
DECLARE_COMPONENT_VERSION("ZXTune Decoders", "0.0.11",
"ZXTune (C) 2008 - 2026 by Vitamin/CAIG.\n"
"based on r5112\n"
"foobar2000 plugin by djdron (C) 2013 - 2026.\n"
"https://github.com/djdron/zxtune/tree/cmake\n\n"

"Technical credits:\n"
"AYEmul sources by S.Bulba\n"
"AYFly sources by Ander\n"
"xPlugins sources by elf/2\n"
"zlib library by Jean-loup Gailly and Mark Adler\n"
"z80ex library by Boo-boo\n"
"{fmt} by Victor Zverovich\n"
"Pusher sources by Himik/ZxZ\n"
"lhasa library by Simon Howard\n"
"libxmp library by Claudio Matsuoka\n"
"libsidplayfp by Simon White, Antti Lankila and Leandro Nini\n"
"snes_spc library by Shay Green\n"
"Game_Music_Emu library by Shay Green and Chris Moeller\n"
"HVL2WAV sources by Peter Gordon\n"
"Highly Experimental library by Neill Corlett\n"
"lazyusf2 library by Christopher Snowhill\n"
"mGBA sources by Jeffrey Pfau\n"
"vio2sf library by Christopher Snowhill\n"
"Highly Threoretical library by Neill Corlett and Christopher Snowhill\n"
"ASAP library by Piotr Fusik\n"
"v2m-player library by Farbrausch and Joakim L. Gilje\n"
"libvgm library by Valley Bell\n"
"sseqplayer by Naram Qashat, fincs and Christopher Snowhill\n"
"openmpt library by Jörn ‘manx’ Heusipp, Johannes ‘Saga Musix’ Schultz and Olivier Lapicque\n"
);

// This will prevent users from renaming your component around (important for proper troubleshooter behaviors) or loading multiple instances of it.
VALIDATE_COMPONENT_FILENAME("foo_input_zxtune.dll");

extern const GUID preferences_guid;

// core errors are not std::exception, so player can't handle them
template<class F>
static auto TranslateErrors(F&& f)
{
	try
	{
		return f();
	}
	catch(const Error& e)
	{
		pfc::throw_exception_with_message<exception_io_data>(e.GetText().c_str());
	}
}

// No inheritance. Our methods get called over input framework templates. See input_singletrack_impl for descriptions of what each method does.
class input_zxtune : public input_stubs
{
public:
	enum
	{
		raw_bits_per_sample = 16,
		raw_channels = 2,
		raw_sample_rate = 44100,

		raw_bytes_per_sample = raw_bits_per_sample / 8,
		raw_total_sample_width = raw_bytes_per_sample * raw_channels,
	};

	input_zxtune() : params(Parameters::Container::Create()) {}
	~input_zxtune() { close(); }

	void open(service_ptr_t<file> p_filehint, const char* p_path, t_input_open_reason p_reason, abort_callback& p_abort);
	void close();
	unsigned get_subsong_count();
	t_uint32 get_subsong(unsigned p_index);
	void get_info(t_uint32 p_subsong, file_info& p_info, abort_callback& p_abort);
	t_filestats get_file_stats(abort_callback & p_abort) { return m_file->get_stats(p_abort); }
	t_filestats2 get_stats2(uint32_t f, abort_callback& a) { return m_file->get_stats2_(f, a); }

	void decode_initialize(t_uint32 p_subsong, unsigned p_flags, abort_callback& p_abort);
	bool decode_run(audio_chunk& p_chunk, abort_callback& p_abort);
	void decode_seek(double p_seconds, abort_callback& p_abort);
	bool decode_can_seek() { return true; }
	bool decode_get_dynamic_info(file_info & p_out, double & p_timestamp_delta) { return false; }
	bool decode_get_dynamic_info_track(file_info & p_out, double & p_timestamp_delta) { return false; }
	void decode_on_idle(abort_callback & p_abort) {}

	void retag_set_info(t_uint32 p_subsong, const file_info & p_info,abort_callback & p_abort) { throw exception_io_unsupported_format(); }
	void retag_commit(abort_callback & p_abort) {}
	void remove_tags(abort_callback& p_abort) {}

	static bool g_is_our_content_type(const char * p_content_type) { return false; } // match against supported mime types here
	static bool g_is_our_path(const char* p_path, const char* p_extension);

	static const char* g_get_name() { return "ZXTune Decoders"; }
	static GUID g_get_guid();
	static GUID g_get_preferences_guid() { return preferences_guid; }

private:
	void ParseModules(abort_callback& p_abort);
	Module::Holder::Ptr OpenModule(const std::string& subname, abort_callback& p_abort);
	std::string SubName(t_uint32 p_subsong);

private:
	pfc::array_t<t_uint8>	m_buffer;
	service_ptr_t<file>		m_file;
	std::string				m_file_path;
	Binary::Container::Ptr	input_file;

	struct ModuleDesc
	{
		Module::Holder::Ptr module;
		std::string			subname;
	};
	typedef std::vector<ModuleDesc> Modules;
	Modules					input_modules;
	Module::Holder::Ptr		input_module;
	ZXTune::PlayerWrapper::Ptr input_player;
	bool input_eof = false;
	bool apply_options = false; // while playing
	unsigned options_counter = 0;

	Parameters::Accessor::Ptr params;

	static_api_ptr_t<metadb> meta_db;

	const char* ZXTUNE_SUBNAME = "ZXTUNE_SUBNAME";
};

static input_factory_t<input_zxtune> g_input_zxtune_factory;

void input_zxtune::open(service_ptr_t<file> p_filehint, const char * p_path,t_input_open_reason p_reason,abort_callback & p_abort)
{
	if (p_reason == input_open_info_write)
		throw exception_io_unsupported_format();//our input does not support retagging.
	m_file_path = p_path;
	m_file = p_filehint;//p_filehint may be null, hence next line
	input_open_file_helper(m_file,p_path,p_reason,p_abort);//if m_file is null, opens file with appropriate privileges for our operation (read/write for writing tags, read-only otherwise).
	t_size size = (t_size)m_file->get_size(p_abort);
	Binary::Dump data(size);
	m_file->read(data.data(), size, p_abort);
	input_file = Binary::CreateContainer(std::move(data));
	if(!input_file)
		throw exception_io_unsupported_format();
	if(p_reason == input_open_info_read || m_file->is_remote())
		ParseModules(p_abort);
}	
// pfc::scan_filename doesn't separate the archive from the file in it on Mac: unpack://7z|<length>|<archive>|<file>
static size_t FileNamePos(const std::string& path)
{
	const size_t pos = pfc::scan_filename(path.c_str());
	pfc::string8 archive, file;
	if(archive_impl::g_is_unpack_path(path.c_str()) && archive_impl::g_parse_unpack_path(path.c_str(), archive, file))
		return std::max<size_t>(pos, path.length() - file.length());
	return pos;
}
class FoobarFilesSource : public Module::AdditionalFilesSource
{
public:
	FoobarFilesSource(abort_callback& _abort, const std::string& _file_path)
		: m_abort(_abort)
		, file_dir(_file_path.substr(0, FileNamePos(_file_path)).c_str()) //keep trailing separator
	{
	}
	virtual Binary::Container::Ptr Get(StringView _name) const override
	{
		const std::string name(_name);
		const auto cache = FilesCache::Current();
		if(cache)
		{
			if(const auto cached = cache->Find(file_dir.c_str(), name))
				return cached;
		}
		pfc::string8 file_path = file_dir;
		file_path.add_string(_name.data(), _name.length());
		service_ptr_t<file> file;
		input_open_file_helper(file, file_path.c_str(), input_open_info_read, m_abort);
		t_size size = (t_size)file->get_size(m_abort);
		Binary::Dump data(size);
		file->read(data.data(), size, m_abort);
		auto input_file = Binary::CreateContainer(std::move(data));
		if(!input_file)
			throw exception_io_unsupported_format();
		if(cache)
			cache->Add(name, input_file);
		return input_file;
	}
private:
	abort_callback& m_abort;
	pfc::string8 file_dir;
};
// Files required by the module or the optional one with almost the same name
static void ResolveFiles(const Module::Holder& holder, const std::string& file_path, abort_callback& p_abort)
{
	struct OptionalFilesSource : public FoobarFilesSource
	{
		using FoobarFilesSource::FoobarFilesSource;
		Binary::Container::Ptr Get(StringView _name) const override
		{
			try
			{
				return FoobarFilesSource::Get(_name);
			}
			catch(const exception_aborted&)
			{
				throw;
			}
			catch(const std::exception&)
			{
				return {};
			}
		}
	};
	if(const auto files = dynamic_cast<const Module::AdditionalFiles*>(&holder))
	{
		const FoobarFilesSource source(p_abort, file_path);
		Module::ResolveAdditionalFiles(source, *files);
	}
	else if(const auto companion = dynamic_cast<const Module::CompanionFile*>(&holder))
	{
		if(filesystem::g_is_remote_safe(file_path.c_str()))
			return;
		const OptionalFilesSource source(p_abort, file_path);
		Module::ResolveCompanionFile(source, file_path.substr(FileNamePos(file_path)), *companion);
	}
}
void input_zxtune::ParseModules(abort_callback& p_abort)
{
	struct ModuleDetector : public Module::DetectCallback
	{
		ModuleDetector(Modules* _mods, abort_callback& _abort, const std::string& _file_path) : modules(_mods), abort(_abort), file_path(_file_path) {}
		Parameters::Container::Ptr CreateInitialProperties(StringView subpath) const override
		{
			return Parameters::Container::Create();
		}
		virtual void ProcessModule(const ZXTune::DataLocation& location, const ZXTune::Plugin&, Module::Holder::Ptr holder) override
		{
			ModuleDesc m;
			m.module = holder;
			m.subname = location.GetPath()->AsString();
			if(m.subname.empty())
			{
				ResolveFiles(*holder, file_path, abort);
			}
			modules->push_back(m);
		}
		virtual Log::ProgressCallback* GetProgress() const override { return NULL; }
		Modules* modules;
		abort_callback& abort;
		const std::string& file_path;
	};

	ModuleDetector md(&input_modules, p_abort, m_file_path);

	TranslateErrors([&] { ZXTune::GetService().DetectModules(input_file, md); });
	if(input_modules.empty())
	{
		input_file.reset();
		throw exception_io_unsupported_format();
	}
}
Module::Holder::Ptr input_zxtune::OpenModule(const std::string& subname, abort_callback& p_abort)
{
	Module::Holder::Ptr result;
	try
	{
		result = ZXTune::GetService().OpenModule(input_file, subname, Parameters::Container::Create());
	}
	catch(const Error&)
	{
	}
	if(!result && subname.empty())
	{
		//file was added to playlist as a single track by the previous versions (e.g. KSS), play the first one
		ParseModules(p_abort);
		result = input_modules.front().module;
		input_modules.clear();
	}
	if(result && subname.empty())
	{
		TranslateErrors([&] { ResolveFiles(*result, m_file_path, p_abort); });
	}
	return result;
}
void input_zxtune::close()
{
	if(input_file)
	{
		input_player.reset();
		input_modules.clear();
		input_module.reset();
		input_file.reset();
	}
}
unsigned input_zxtune::get_subsong_count()
{
	//@note: from input_info_reader: multi-subsong handling is disabled for remote files (see: filesystem::is_remote) for performance reasons.
	//Remote files are always assumed to be single-subsong, with null index.
	if(m_file->is_remote())
		return 1;
	return input_modules.size();
}
t_uint32 input_zxtune::get_subsong(unsigned p_index)
{
	if(get_subsong_count() > 1)
		return p_index + 1; // numerate 1..count
	else
		return 0;
}
std::string input_zxtune::SubName(t_uint32 p_subsong)
{
	metadb_handle_ptr h;
	meta_db->handle_create(h, playable_location_impl(m_file_path.c_str(), p_subsong));
	file_info_impl fi;
	h->get_info(fi);
	const char* subname = fi.meta_get(ZXTUNE_SUBNAME, 0);
	if(subname)
		return subname;
	return std::string();
}

void input_zxtune::get_info(t_uint32 p_subsong, file_info & p_info,abort_callback & p_abort)
{
	Module::Information mi;
	Parameters::Accessor::Ptr props;
	std::string subname;
	if(!input_modules.empty())
	{
		t_uint32 idx = p_subsong;
		if(idx > input_modules.size())
			idx = input_modules.size();
		if(idx)
			--idx;
		const auto& m = input_modules[idx].module;
		TranslateErrors([&] { mi = m->GetModuleInformation(); props = m->GetModuleProperties(); });
		subname = input_modules[idx].subname;
		if(!subname.empty())
			p_info.meta_set(ZXTUNE_SUBNAME, subname.c_str());
	}
	else
	{
		subname = SubName(p_subsong);
		if(!input_module)
			input_module = OpenModule(subname, p_abort);
		Module::Holder::Ptr m = input_module;
		if(!m)
			throw exception_io_unsupported_format();

		TranslateErrors([&] { mi = m->GetModuleInformation(); props = m->GetModuleProperties(); });
	}

	double len = mi.Duration.CastTo<Time::Microsecond>().Get()/1e6;
	p_info.set_length(len);
	Parameters::IntType size;
	if(Parameters::FindValue(*props, Module::ATTR_SIZE, size))
		p_info.info_calculate_bitrate(size, len);

	//note that the values below should be based on contents of the file itself, NOT on user-configurable variables for an example. To report info that changes independently from file contents, use get_dynamic_info/get_dynamic_info_track instead.
	p_info.info_set_int("samplerate", raw_sample_rate);
	p_info.info_set_int("channels", raw_channels);
	p_info.info_set_int("bitspersample", raw_bits_per_sample);
	p_info.info_set("encoding", "synthesized");
	const auto tags = ZXTune::ReadTags(*props);
	const auto set_info = [&p_info](const char* name, const std::string& value)
	{
		if(!value.empty())
			p_info.info_set(name, value.c_str());
	};
	const auto set_meta = [&p_info](const char* name, const std::string& value)
	{
		if(!value.empty())
			p_info.meta_set(name, value.c_str());
	};
	set_info("codec", tags.type);
	set_info("tool", tags.tool);
	set_info("platform", tags.platform);
	//@note: PERFORMER should not be used for anything but people, %artist% takes it if there is no ARTIST
	set_meta("ARTIST", tags.author);
	set_meta("TITLE", !tags.title.empty() ? tags.title : subname);
	set_meta("ALBUM", tags.album);
	set_meta("DATE", tags.date);
	set_meta("COMMENT", tags.CommentOrSamples());
	if(input_modules.size() > 1)
	{
		p_info.meta_set("TRACKNUMBER", pfc::format_uint(p_subsong));
		p_info.meta_set("TOTALTRACKS", pfc::format_uint(input_modules.size()));
	}
}
void input_zxtune::decode_initialize(t_uint32 p_subsong, unsigned p_flags, abort_callback & p_abort)
{
	std::string subname = SubName(p_subsong);
	if(!input_module)
		input_module = OpenModule(subname, p_abort);
	if(!input_module)
		throw exception_io_unsupported_format(); 

	input_player = TranslateErrors([&] { return ZXTune::PlayerWrapper::Create(*input_module); });
	input_eof = false;
	apply_options = (p_flags & input_flag_playback) != 0; // the result of converting should not depend on changes made during it
	options_counter = 0;
	if(!input_player)
		throw exception_io_unsupported_format();

	auto props = input_module->GetModuleProperties();
	String type;
	if(props && Parameters::FindValue(*props, Module::ATTR_TYPE, type))
	{
		using namespace ZXTune;
		auto it = std::find_if(PlayerPlugins().begin(), PlayerPlugins().end(), [&type](const PlayerPlugin::Ptr& p) { return p->Id() == type; });
		if(it != PlayerPlugins().end())
		{
			console::formatter out;
			auto it_desc = (*it)->Description();
			pfc::string desc(it_desc.data(), it_desc.length());
			out << "ZXTune: using codec " << type.c_str() << " (" << desc << ")";
		}
	}
}
bool input_zxtune::decode_run(audio_chunk & p_chunk,abort_callback & p_abort)
{
	enum { deltaread = 1024, options_check_period = 4 }; // about 0.1 second
	if(input_eof) return false;
	if(apply_options && ++options_counter >= options_check_period)
	{
		options_counter = 0;
		TranslateErrors([&] { input_player->ApplyOptions(); });
	}
	m_buffer.set_size(deltaread * raw_total_sample_width);
	t_size deltaread_done = TranslateErrors([&] { return input_player->RenderSound(reinterpret_cast<Sound::Sample*>(m_buffer.get_ptr()), deltaread); });
	if(deltaread_done == 0) return false;//EOF
	p_chunk.set_data_fixedpoint(m_buffer.get_ptr(),deltaread_done * raw_total_sample_width,raw_sample_rate,raw_channels,raw_bits_per_sample,audio_chunk::g_guess_channel_config(raw_channels));
	input_eof = deltaread_done != deltaread; // the last chunk may be incomplete, EOF is reported by the next call
	return true;
}
void input_zxtune::decode_seek(double p_seconds,abort_callback & p_abort)
{
	TranslateErrors([&] { input_player->Seek(p_seconds); });
	input_eof = false;
}
bool input_zxtune::g_is_our_path(const char* p_path, const char* p_extension)
{
	for(const auto& ext : ZXTune::SupportedExts())
	{
		if(stricmp_utf8(p_extension, ext.c_str()) == 0)
			return true;
	}
	return false;
}
GUID input_zxtune::g_get_guid()
{
	static const GUID ZXTune_GUID = { 0x993f9a65, 0x2a67, 0x4bd5, { 0x97, 0xc2, 0x2d, 0x45, 0x53, 0xe4, 0xef, 0x96 } };
	return ZXTune_GUID;
}
