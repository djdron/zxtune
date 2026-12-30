// Minimal foobar2000 replacement for Linux: opens and plays files using the component,
// prints everything the component returns and hash of the sound, so output of two builds can be compared with diff
// usage: foo_host [--set <option>=<number>]... [--change <option>=<number>]... <files...>
//        foo_host --info | --options
// names of the options are in foo_options.cpp, without "foo_input_zxtune."

#include <SDK/foobar2000.h>
#include <SDK/component.h>
#include <SDK/configStore.h>
#include <SDK/hasher_md5.h>
#include <SDK/input_file_type.h>
#include <shared/shared.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <strings.h>

static int failures = 0;

#define CHECK(c) do { if(!(c)) { ++failures; printf("CHECK FAILED: %s\n", #c); } } while(0)
// for methods the component isn't expected to call
#define UNEXPECTED(result) { ++failures; printf("UNEXPECTED CALL: %s\n", __PRETTY_FUNCTION__); return result; }

// FNV-1a
struct Hash
{
	uint64_t value = 14695981039346656037ull;
	void Add(uint8_t v) { value = (value ^ v) * 1099511628211ull; }
};

// functions of shared.dll

int stricmp_utf8(const char* a, const char* b) noexcept { return strcasecmp(a, b); }
int stricmp_utf8_ex(const char* a, t_size len_a, const char* b, t_size len_b) noexcept
{
	const std::string sa(a, strnlen(a, len_a)), sb(b, strnlen(b, len_b));
	return strcasecmp(sa.c_str(), sb.c_str());
}
unsigned uCharUpper(unsigned c) { return c < 128 ? toupper(c) : c; }

namespace fb2k { void crashOnException(std::function<void()> f, const char*) { f(); } }

// files

class HostFile : public file
{
public:
	static file::ptr Open(const char* path)
	{
		std::ifstream stream(path, std::ios::binary);
		if(!stream)
		{
			printf("|missing: %s", path);
			throw exception_io_not_found();
		}
		auto result = fb2k::service_new<HostFile>();
		result->data.assign(std::istreambuf_iterator<char>(stream), {});
		return result;
	}
	t_size read(void* buf, t_size len, abort_callback&) override
	{
		len = std::min<t_size>(len, data.size() - pos);
		memcpy(buf, data.data() + pos, len);
		pos += len;
		return len;
	}
	void write(const void*, t_size, abort_callback&) override { throw exception_io_denied(); }
	t_filesize get_size(abort_callback&) override { return data.size(); }
	t_filesize get_position(abort_callback&) override { return pos; }
	void resize(t_filesize, abort_callback&) override { throw exception_io_denied(); }
	void seek(t_filesize position, abort_callback&) override
	{
		if(position > data.size())
			throw exception_io_seek_out_of_range();
		pos = position;
	}
	bool can_seek() override { return true; }
	bool get_content_type(pfc::string_base&) override { return false; }
	void reopen(abort_callback&) override { pos = 0; }
	bool is_remote() override { return false; }

private:
	std::vector<char> data;
	size_t pos = 0;
};

// replaces the function from SDK (see -z muldefs in foo_host.cmake), so filesystem services are not needed
void input_open_file_helper(service_ptr_t<file>& f, const char* path, t_input_open_reason, abort_callback&)
{
	if(f.is_empty())
		f = HostFile::Open(path);
}

// tracks database

using TrackId = std::pair<std::string, unsigned>;
static std::map<TrackId, file_info_impl> tracks;

class HostTrack : public metadb_handle
{
public:
	playable_location_impl location;

	const playable_location& get_location() const override { return location; }
	void metadb_lock() override {}
	void metadb_unlock() override {}
	bool is_info_loaded() const override { return Find() != nullptr; }
	bool get_info(file_info& info) const override
	{
		const file_info* found = Find();
		if(found)
			info = *found;
		return found != nullptr;
	}
	bool get_info_async(file_info& info) const override { return get_info(info); }

	using Script = service_ptr_t<titleformat_object>;
	using Info = metadb_info_container::ptr;
	bool format_title(titleformat_hook*, pfc::string_base&, const Script&, titleformat_text_filter*) override UNEXPECTED(false)
	bool format_title_nonlocking(titleformat_hook*, pfc::string_base&, const Script&, titleformat_text_filter*) override UNEXPECTED(false)
	void format_title_from_external_info(const file_info&, titleformat_hook*, pfc::string_base&, const Script&, titleformat_text_filter*) override UNEXPECTED()
	void format_title_from_external_info_nonlocking(const file_info&, titleformat_hook*, pfc::string_base&, const Script&, titleformat_text_filter*) override UNEXPECTED()
	t_filestats get_filestats() const override UNEXPECTED(filestats_invalid)
	bool get_info_locked(const file_info*&) const override UNEXPECTED(false)
	bool is_info_loaded_async() const override UNEXPECTED(false)
	bool get_info_async_locked(const file_info*&) const override UNEXPECTED(false)
	bool get_browse_info(file_info&, t_filetimestamp&) const override UNEXPECTED(false)
	bool get_browse_info_locked(const file_info*&, t_filetimestamp&) const override UNEXPECTED(false)
	bool get_info_ref(Info&) const override UNEXPECTED(false)
	bool get_async_info_ref(Info&) const override UNEXPECTED(false)
	void get_browse_info_ref(Info&, Info&) const override UNEXPECTED()
	Info get_info_ref() const override UNEXPECTED({})
	Info get_async_info_ref() const override UNEXPECTED({})

private:
	const file_info* Find() const
	{
		const auto it = tracks.find(TrackId(location.get_path(), location.get_subsong()));
		return it != tracks.end() ? &it->second : nullptr;
	}
};

class HostMetadb : public metadb
{
public:
	void database_lock() override {}
	void database_unlock() override {}
	void handle_create(metadb_handle_ptr& out, const playable_location& location) override
	{
		auto track = fb2k::service_new<HostTrack>();
		track->location = location;
		out = track;
	}
};

// not a real MD5, only the same result for the same data is needed
class HostHasher : public hasher_md5
{
public:
	void initialize(hasher_md5_state& state) override { Save(state, Hash()); }
	void process(hasher_md5_state& state, const void* data, t_size len) override
	{
		Hash hash;
		memcpy(&hash, state.m_data, sizeof(hash));
		for(t_size i = 0; i < len; ++i)
			hash.Add(static_cast<const uint8_t*>(data)[i]);
		Save(state, hash);
	}
	hasher_md5_result get_result(const hasher_md5_state& state) override
	{
		hasher_md5_result result = {};
		memcpy(result.m_data, state.m_data, sizeof(Hash));
		return result;
	}

private:
	static void Save(hasher_md5_state& state, const Hash& hash) { memcpy(state.m_data, &hash, sizeof(hash)); }
};

// settings

static std::map<std::string, int64_t> changes; // options changed while playing
static std::map<std::string, int64_t>* options = nullptr;

class HostConfig : public fb2k::configStore
{
public:
	std::map<std::string, int64_t> ints;
	std::map<std::string, std::string> strings;
	std::set<std::string> unused; // names from the command line, which are not requested by the component

	fb2k::objRef acquireTransactionScope() override { return {}; }
	void commitBlocking() override {}

	int64_t getConfigInt(const char* name, int64_t def) override
	{
		const auto it = ints.find(name);
		unused.erase(name);
		return it != ints.end() ? it->second : def;
	}
	void setConfigInt(const char* name, int64_t value) override { ints[name] = value; }
	void deleteConfigInt(const char* name) override { ints.erase(name); }

	fb2k::stringRef getConfigString(const char* name, fb2k::stringRef def) override
	{
		const auto it = strings.find(name);
		return it != strings.end() ? fb2k::makeString(it->second.c_str()) : def;
	}
	void setConfigString(const char* name, const char* value) override { strings[name] = value; }
	void deleteConfigString(const char* name) override { strings.erase(name); }

	double getConfigFloat(const char*, double def) override { return def; }
	void setConfigFloat(const char*, double) override UNEXPECTED()
	void deleteConfigFloat(const char*) override UNEXPECTED()

	fb2k::memBlockRef getConfigBlob(const char*, fb2k::memBlockRef def) override { return def; }
	void setConfigBlob(const char*, const void*, size_t) override UNEXPECTED()
	void setConfigBlob(const char*, fb2k::memBlockRef) override UNEXPECTED()
	void deleteConfigBlob(const char*) override UNEXPECTED()

	void addNotify(const char*, fb2k::configStoreNotify*) override {}
	void removeNotify(const char*, fb2k::configStoreNotify*) override {}
	void callNotify(const char*) override {}
	fb2k::arrayRef listDomainValues(const char*, bool) override UNEXPECTED({})
};

// services: ones of the host and all registered by the component

class Host : public foobar2000_api
{
public:
	template<class T>
	void Add(service_ptr service) { Class(T::class_guid).services.push_back(service); }

	service_class_ref service_enum_find_class(const GUID& guid) override { return &Class(guid); }
	t_size service_enum_get_count(service_class_ref ref) override
	{
		const auto& cls = *static_cast<const ServiceClass*>(ref);
		return cls.services.size() + cls.factories.size();
	}
	bool service_enum_create(service_ptr_t<service_base>& out, service_class_ref ref, t_size index) override
	{
		const auto& cls = *static_cast<const ServiceClass*>(ref);
		if(index < cls.services.size())
			out = cls.services[index];
		else if(index - cls.services.size() < cls.factories.size())
			cls.factories[index - cls.services.size()]->instance_create(out);
		else
			return false;
		return out.is_valid();
	}
	fb2k::hwnd_t get_main_window() override { return 0; }
	bool assert_main_thread() override { return true; }
	bool is_main_thread() override { return true; }
	bool is_shutting_down() override { return false; }
	const char* get_profile_path() override { return "/tmp"; }
	bool is_initializing() override { return false; }
	bool is_portable_mode_enabled() override { return false; }
	bool is_quiet_mode_enabled() override { return true; }

private:
	struct ServiceClass
	{
		std::vector<service_ptr> services;
		std::vector<service_factory_base*> factories;
	};
	ServiceClass& Class(const GUID& guid)
	{
		const std::string key(reinterpret_cast<const char*>(&guid), sizeof(guid));
		const auto added = classes.try_emplace(key);
		ServiceClass& cls = added.first->second;
		if(added.second)
		{
			for(auto* f = service_factory_base::__internal__list; f; f = f->__internal__next)
			{
				if(f->get_class_guid() == guid)
					cls.factories.push_back(f);
			}
		}
		return cls;
	}
	std::map<std::string, ServiceClass> classes;
};

static void PrintInfo()
{
	componentversion::ptr version;
	service_enum_t<componentversion> versions;
	while(versions.next(version))
	{
		pfc::string8 name, number, about;
		version->get_component_name(name);
		version->get_component_version(number);
		version->get_about_message(about);
		printf("%s %s\n%s\n", name.c_str(), number.c_str(), about.c_str());
	}
	input_file_type::ptr type;
	service_enum_t<input_file_type> types;
	while(types.next(type))
	{
		for(unsigned i = 0; i < type->get_count(); ++i)
		{
			pfc::string8 name, mask;
			type->get_name(i, name);
			type->get_mask(i, mask);
			printf("%s: %s\n", name.c_str(), mask.c_str());
		}
	}
}

static void PrintOptions(const GUID& parent, int level)
{
	std::vector<advconfig_entry::ptr> entries;
	advconfig_entry::ptr entry;
	service_enum_t<advconfig_entry> all;
	while(all.next(entry))
	{
		if(entry->get_parent() == parent)
			entries.push_back(entry);
	}
	std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) { return a->get_sort_priority() < b->get_sort_priority(); });
	for(const auto& e : entries)
	{
		pfc::string8 name;
		e->get_name(name);
		printf("%*s", level * 3, "");
		advconfig_entry_checkbox::ptr checkbox;
		if(e->service_query_t(checkbox))
			printf(checkbox->is_radio() ? "(%c) " : "[%c] ", checkbox->get_state() ? 'x' : ' ');
		printf("%s", name.c_str());
		advconfig_entry_string::ptr string;
		if(e->service_query_t(string))
		{
			pfc::string8 value;
			string->get_state(value);
			printf(": %s", value.c_str());
		}
		printf("\n");
		PrintOptions(e->get_guid(), level + 1);
	}
}

static void PlayTrack(const input_entry::ptr& input, const char* path, unsigned id, double length)
{
	const unsigned RATE = 44100;
	abort_callback_dummy abort;
	input_decoder::ptr decoder;
	input->open_for_decoding(decoder, HostFile::Open(path), path, abort);
	// the real player may do it too
	file_info_impl info;
	decoder->get_info(id, info, abort);
	CHECK(info.get_length() == length);
	decoder->initialize(id, changes.empty() ? 0 : input_flag_playback, abort);

	Hash hash;
	double peak = 0;
	double width = 0; // maximal difference between channels
	audio_chunk_impl chunk;
	const auto play = [&](unsigned seconds)
	{
		uint64_t played = 0;
		while(played < uint64_t(seconds) * RATE && decoder->run(chunk, abort))
		{
			CHECK(chunk.get_sample_rate() == RATE && chunk.get_channels() == 2);
			played += chunk.get_sample_count();
			for(size_t i = 0; i < chunk.get_used_size(); ++i)
			{
				const double sample = chunk.get_data()[i];
				const int value = int(lrint(sample * 32768));
				hash.Add(uint8_t(value));
				hash.Add(uint8_t(value >> 8));
				peak = std::max(peak, std::fabs(sample));
				if(i % 2)
					width = std::max(width, std::fabs(sample - chunk.get_data()[i - 1]));
			}
		}
		return played;
	};
	const auto original = *options;
	if(!changes.empty())
	{
		play(4);
		const double before = width;
		for(const auto& c : changes)
			(*options)[c.first] = c.second;
		play(1);
		width = 0;
		play(3);
		printf(" stereo width before the change %.4f, after %.4f\n", before, width);
	}
	const auto start = play(8);
	CHECK(decoder->can_seek());
	decoder->seek(length / 2, abort);
	const auto middle = play(2);
	decoder->seek(0, abort);
	const auto again = play(1);
	printf(" >%u samples=%llu+%llu+%llu|peak=%.3f|%016llx\n", id, (unsigned long long)start, (unsigned long long)middle, (unsigned long long)again, peak,
		(unsigned long long)hash.value);
	*options = original;
}

static void PlayFile(const input_entry::ptr& input, const char* path)
{
	const char* dot = strrchr(path, '.');
	printf("%s|ours=%d", path, input->is_our_path(path, dot ? dot + 1 : ""));
	try
	{
		abort_callback_dummy abort;
		input_info_reader::ptr reader;
		input->open_for_info_read(reader, HostFile::Open(path), path, abort);
		const unsigned count = reader->get_subsong_count();
		printf("|subsongs=%u\n", count);
		std::vector<std::pair<unsigned, double>> subsongs;
		for(unsigned i = 0; i < count; ++i)
		{
			const unsigned id = reader->get_subsong(i);
			file_info_impl info;
			reader->get_info(id, info, abort);
			printf(" #%u length=%.3f", id, info.get_length());
			for(t_size k = 0; k < info.meta_get_count(); ++k)
				printf("|%s=%s", info.meta_enum_name(k), info.meta_enum_value(k, 0));
			for(t_size k = 0; k < info.info_get_count(); ++k)
				printf("|%s=%s", info.info_enum_name(k), info.info_enum_value(k));
			printf("\n");
			subsongs.emplace_back(id, info.get_length());
			tracks[TrackId(path, id)] = info;
		}
		reader.release();
		for(const auto& [id, length] : subsongs)
			PlayTrack(input, path, id, length);
	}
	catch(const std::exception& e)
	{
		printf("|not played: %s\n", e.what());
	}
	tracks.clear();
	fflush(stdout);
}

int main(int argc, char** argv)
{
	static Host host;
	g_foobar2000_api = &host;
	const auto config = fb2k::service_new<HostConfig>();
	host.Add<metadb>(fb2k::service_new<HostMetadb>());
	host.Add<hasher_md5>(fb2k::service_new<HostHasher>());
	host.Add<fb2k::configStore>(config);
	options = &config->ints;

	input_entry::ptr input;
	service_enum_t<input_entry> inputs;
	if(!inputs.first(input))
	{
		printf("the component has no input\n");
		return 1;
	}
	int arg = 1;
	for(; arg + 1 < argc && (!strcmp(argv[arg], "--set") || !strcmp(argv[arg], "--change")); arg += 2)
	{
		const std::string option = argv[arg + 1];
		const auto pos = option.find('=');
		char* end = nullptr;
		const long long value = pos != option.npos ? strtoll(option.c_str() + pos + 1, &end, 10) : 0;
		if(!end || end == option.c_str() + pos + 1 || *end)
		{
			printf("wrong option: %s\n", option.c_str());
			return 1;
		}
		const std::string name = "foo_input_zxtune." + option.substr(0, pos);
		(strcmp(argv[arg], "--change") ? config->ints : changes)[name] = value;
		config->unused.insert(name);
	}
	if(arg == argc)
	{
		printf("usage: foo_host [--set <option>=<number>]... [--change <option>=<number>]... <files...>\n       foo_host --info | --options\n");
		return 1;
	}
	if(!strcmp(argv[arg], "--info"))
		PrintInfo();
	else if(!strcmp(argv[arg], "--options"))
		PrintOptions(advconfig_entry::guid_branch_decoding, 0);
	else
	{
		for(; arg < argc; ++arg)
			PlayFile(input, argv[arg]);
	}
	for(const auto& name : config->unused)
	{
		++failures;
		printf("unknown option: %s\n", name.c_str());
	}
	if(failures)
		printf("failures: %d\n", failures);
	return failures ? 1 : 0;
}
