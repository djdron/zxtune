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

// Library / Reload info of ZXTune files
// The standard command opens tracks one by one, it takes forever for solid archives: everything before the track
// is unpacked every time. Here every archive is read once.

#define UNICODE
#include <SDK/foobar2000.h>
#undef UNICODE
#undef min
#undef max

#include <core/plugins/player_plugin.h>

#include <map>
#include <memory>
#include <set>
#include <string>

#include "files_cache.h"

namespace ZXTune
{
const std::vector<PlayerPlugin::Ptr>& PlayerPlugins();
}
//namespace ZXTune

namespace
{

// 0b6c1a52-7c39-4d0e-9a53-3f0f2f7d8e61
const GUID reload_info_guid = { 0x0b6c1a52, 0x7c39, 0x4d0e, { 0x9a, 0x53, 0x3f, 0x0f, 0x2f, 0x7d, 0x8e, 0x61 } };

typedef std::set<std::string> Paths;

bool is_running = false; // main thread only

// uses only the information known to the player, files are not opened
Paths FindLibraryFiles()
{
	std::set<std::string> codecs;
	ZXTune::PlayerPlugin::Enumerate(); // the list is filled on the first use
	for(const auto& p : ZXTune::PlayerPlugins())
		codecs.insert(std::string(p->Id()));

	metadb_handle_list items;
	library_manager::get()->get_all_items(items);
	Paths paths;
	for(t_size i = 0; i < items.get_count(); ++i)
	{
		metadb_info_container::ptr container;
		if(!items[i]->get_info_ref(container))
			continue;
		const file_info& info = container->info();
		const char* codec = info.info_get("codec");
		const char* encoding = info.info_get("encoding");
		if(codec && encoding && !strcmp(encoding, "synthesized") && codecs.count(codec))
			paths.insert(items[i]->get_path());
	}
	return paths;
}

class ReloadInfo : public threaded_process_callback
{
public:
	explicit ReloadInfo(Paths _paths) : paths(std::move(_paths)), total(paths.size()) {}

	void on_init(ctx_t) override { is_running = true; }
	void run(threaded_process_status& status, abort_callback& abort) override
	{
		hints = metadb_hint_list_v3::create();
		FilesCache cache;
		std::map<std::string, Paths> archives;
		for(const auto& path : paths)
		{
			pfc::string8 archive, file;
			if(archive_impl::g_parse_unpack_path(path.c_str(), archive, file))
				archives[archive.c_str()].insert(path);
			else
				Reload(path, nullptr, status, abort);
		}
		for(auto& a : archives)
		{
			if(a.second.size() > 1)
				ReloadArchive(a.first, a.second, status, abort);
			// the only file or the ones not found while listing
			for(const auto& path : a.second)
				Reload(path, nullptr, status, abort);
		}
	}
	void on_done(ctx_t, bool aborted) override
	{
		is_running = false;
		if(hints.is_valid())
			hints->on_done(); // what is done before the abort is applied too
		hints.release();
		FB2K_console_formatter() << "ZXTune: information of " << (done - failed) << " files is reloaded"
			<< (aborted ? " (aborted)" : "") << ", failed: " << failed;
	}

private:
	// removes processed files from the list
	void ReloadArchive(const std::string& archive_path, Paths& files, threaded_process_status& status, abort_callback& abort)
	{
		try
		{
			const auto archive = archive_v2::tryGet(archive_path.c_str());
			if(archive.is_empty())
				return;
			archive->archive_list_(archive_path.c_str(), nullptr, [&](const char* path, const t_filestats&, file::ptr reader)
			{
				abort.check();
				const auto it = files.find(path);
				if(it == files.end() || reader.is_empty())
					return;
				Reload(path, reader, status, abort);
				files.erase(it);
			}, true, abort);
		}
		catch(const exception_aborted&)
		{
			throw;
		}
		catch(const std::exception& e)
		{
			FB2K_console_formatter() << "ZXTune: unable to list " << archive_path.c_str() << ": " << e.what();
		}
	}
	void Reload(const std::string& path, file::ptr reader, threaded_process_status& status, abort_callback& abort)
	{
		abort.check();
		status.set_item_path(path.c_str());
		status.set_progress(done, total);
		++done;
		try
		{
			input_info_reader::ptr info;
			input_entry::g_open_for_info_read(info, reader, path.c_str(), abort);
			// files are not changed, so information should be replaced regardless of the timestamp
			hints->add_hint_forced_reader(path.c_str(), info, abort);
		}
		catch(const exception_aborted&)
		{
			throw;
		}
		catch(const std::exception& e)
		{
			++failed;
			FB2K_console_formatter() << "ZXTune: unable to reload info of " << path.c_str() << ": " << e.what();
		}
	}

private:
	const Paths paths;
	const size_t total;
	size_t done = 0;
	size_t failed = 0;
	metadb_hint_list_v3::ptr hints;
};

class ReloadInfoCommand : public mainmenu_commands
{
public:
	t_uint32 get_command_count() override { return 1; }
	GUID get_command(t_uint32) override { return reload_info_guid; }
	void get_name(t_uint32, pfc::string_base& out) override { out = "Reload info of ZXTune files"; }
	bool get_description(t_uint32, pfc::string_base& out) override
	{
		out = "Updates information about all the files of the library played by ZXTune, e.g. after update of the component.";
		return true;
	}
	GUID get_parent() override { return mainmenu_groups::library; }
	bool get_display(t_uint32 index, pfc::string_base& text, t_uint32& flags) override
	{
		flags = is_running ? flag_disabled : 0;
		get_name(index, text);
		return true;
	}
	void execute(t_uint32, ctx_t) override
	{
		if(is_running)
			return;
		auto paths = FindLibraryFiles();
		if(paths.empty())
		{
			popup_message::g_show("There are no files played by ZXTune in the library.", "ZXTune");
			return;
		}
		threaded_process::g_run_modeless(fb2k::service_new<ReloadInfo>(std::move(paths)),
			threaded_process::flag_show_abort | threaded_process::flag_show_progress | threaded_process::flag_show_item,
			core_api::get_main_window(), "Reloading info of ZXTune files");
	}
};

mainmenu_commands_factory_t<ReloadInfoCommand> reload_info_factory;

}
//namespace
