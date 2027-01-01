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
#include <xmpin.h>

#include "xmp_options.h"
#include "xmp_options_page.h"

#include <zxtune_plugin/zxtune_player.h>
#include <zxtune_plugin/zxtune_file_types.h>
#include <zxtune_plugin/zxtune_tags.h>

//library includes
#include <binary/container_factories.h>
#include <core/additional_files_resolve.h>
#include <core/module_detect.h>
#include <core/plugins/player_plugin.h>
#include <module/attributes.h>
#include <error.h>

//std includes
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static XMPFUNC_IN*		xmpfin;
static XMPFUNC_MISC*	xmpfmisc;
static XMPFUNC_FILE*	xmpffile;

static const char* about_short = "ZXTune Player (rev.5)";
static const char* about_text = \
"ZXTune (C) 2008 - 2026 by Vitamin/CAIG.\n"
"based on r5112\n"
"XMPlay plugin by djdron (C) 2015 - 2026.\n"
"https://github.com/djdron/zxtune\n\n"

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
"openmpt library by Joern Heusipp, Johannes Schultz and Olivier Lapicque\n";

enum
{
	raw_bits_per_sample = 16,
	raw_channels = 2,
	raw_sample_rate = 44100,

	raw_bytes_per_sample = raw_bits_per_sample / 8,
	raw_total_sample_width = raw_bytes_per_sample * raw_channels,
};

static Binary::Container::Ptr ReadFile(XMPFILE file)
{
	const DWORD size = xmpffile->GetSize(file);
	if(!size)
		return {};
	Binary::Dump data(size);
	DWORD done = 0;
	while(done < size)
	{
		const DWORD got = xmpffile->Read(file, data.data() + done, size - done);
		if(!got)
			return {};
		done += got;
	}
	return Binary::CreateContainer(std::move(data));
}

// Files required by the module (e.g. libraries for minipsf, minigsf etc.), located in the same folder
class XmpFilesSource : public Module::AdditionalFilesSource
{
public:
	XmpFilesSource(const std::string& file_path) : dir(file_path.substr(0, file_path.find_last_of("\\/|") + 1)), name(file_path.substr(dir.size())) {}
	Binary::Container::Ptr Get(StringView file) const override
	{
		const std::string path = dir + std::string(file);
		Binary::Container::Ptr data;
		if(XMPFILE f = xmpffile->Open(path.c_str()))
		{
			data = ReadFile(f);
			xmpffile->Close(f);
		}
		if(!data)
			throw Error(THIS_LINE, "Failed to open " + path);
		return data;
	}
	const std::string& FileName() const { return name; }
private:
	const std::string dir;
	const std::string name;
};

class xmp_zxtune
{
public:
	bool open(const char* filename, XMPFILE file, bool info_only = false)
	{
		// size of the stream is unknown
		if(xmpffile->GetType(file) == XMPFILE_TYPE_NETSTREAM)
			return false;
		if(!filename)
			filename = xmpffile->GetFilename(file);
		try
		{
			input_file = ReadFile(file);
			if(!input_file)
				return false;
			ParseModules(filename ? filename : "");
			return info_only ? !input_modules.empty() : seek_subsong(0);
		}
		catch(...) // exceptions should not leave the plugin
		{
			close();
			return false;
		}
	}
	void ParseModules(const std::string& file_path)
	{
		struct ModuleDetector : public Module::DetectCallback
		{
			ModuleDetector(Modules& _modules, double& _length, const std::string& _file_path) : modules(_modules), length(_length), files_source(_file_path) {}
			Parameters::Container::Ptr CreateInitialProperties(StringView) const override
			{
				return Parameters::Container::Create();
			}
			void ProcessModule(const ZXTune::DataLocation& location, const ZXTune::Plugin&, Module::Holder::Ptr holder) override
			{
				ModuleDesc m;
				m.subname = location.GetPath()->AsString();
				if(m.subname.empty())
				{
					if(const auto files = dynamic_cast<const Module::AdditionalFiles*>(holder.get()))
					{
						try
						{
							Module::ResolveAdditionalFiles(files_source, *files);
						}
						catch(const Error&)
						{
							return; // unable to play without them
						}
					}
					else if(const auto companion = dynamic_cast<const Module::CompanionFile*>(holder.get()))
					{
						Module::ResolveCompanionFile(files_source, files_source.FileName(), *companion);
					}
				}
				const auto props = holder->GetModuleProperties();

				m.module = holder;
				m.length = holder->GetModuleInformation().Duration.CastTo<Time::Microsecond>().Get()/1e6;
				length += m.length;
				Parameters::IntType size = 0;
				if(m.length > 0 && Parameters::FindValue(*props, Module::ATTR_SIZE, size))
					m.bitrate = int(size*8/m.length);

				m.tags = ZXTune::ReadTags(*props);
				if(m.tags.title.empty())
					m.tags.title = m.subname;
				modules.push_back(m);
			}
			Log::ProgressCallback* GetProgress() const override { return NULL; }
			Modules& modules;
			double& length;
			const XmpFilesSource files_source;
		};

		ModuleDetector md(input_modules, length, file_path);
		ZXTune::GetService().DetectModules(input_file, md);
	}
	void close()
	{
		input_player.reset();
		input_modules.clear();
		input_file.reset();
		current = 0;
		length = 0.0;
	}

	DWORD process(float* buffer, DWORD count)
	{
		if(!input_player)
			return 0;
		const unsigned version = OptionsVersion();
		if(options_version != version)
		{
			options_version = version;
			input_player->ApplyOptions();
		}
		std::vector<Sound::Sample> buf(count/raw_channels);
		const size_t samples = input_player->RenderSound(buf.data(), buf.size());
		const float scale = 1.0f/(1 << (Sound::Sample::BITS - 1));
		for(size_t i = 0; i < samples; ++i)
		{
			*buffer++ = scale * buf[i].Left();
			*buffer++ = scale * buf[i].Right();
		}
		return samples*raw_channels;
	}
	bool seek_subsong(size_t subsong)
	{
		if(subsong >= input_modules.size())
			return false;
		input_player.reset();
		current = subsong;
		options_version = OptionsVersion();
		input_player = ZXTune::PlayerWrapper::Create(*input_modules[current].module);
		return !!input_player;
	}
	bool seek(double seconds)
	{
		if(!input_player)
			return false;
		input_player->Seek(seconds);
		return true;
	}

	struct ModuleDesc
	{
		Module::Holder::Ptr module;
		double length = 0.0;
		int bitrate = 0;
		std::string subname;
		ZXTune::Tags tags;
	};

	const ModuleDesc& current_desc() const { return input_modules[current]; }

	Binary::Container::Ptr	input_file;
	typedef std::vector<ModuleDesc> Modules;
	Modules					input_modules;
	size_t					current = 0; // index of the module being played
	ZXTune::PlayerWrapper::Ptr input_player;
	unsigned options_version = 0; // used by the player
	double length = 0.0; // total length of all the subsongs
	bool single_subsong = false;
};

static xmp_zxtune* zxtune = NULL;

static BOOL WINAPI ZXTUNE_CheckFile(const char* filename, XMPFILE file)
{
	const char* fileext = strrchr(filename, '.');
	if(!fileext)
		return false;
	++fileext;
	for(const auto& ext : ZXTune::SupportedExts())
	{
		if(_stricmp(fileext, ext.c_str()) == 0)
			return true;
	}
	return false;
}

// get the tags as a series of NULL-terminated names and values
static const std::string AddTag(const std::string& name, const std::string& value)
{
	assert(!name.empty());
	std::string res;
	if(value.empty())
		return res;
	res += name;
	res += '\0';
	res += value;
	res += '\0';
	return res;
}
static std::string AddTags(const xmp_zxtune::ModuleDesc& m, size_t track)
{
	std::string tags;
	tags += AddTag("filetype",	m.tags.type);
	tags += AddTag("title",		m.tags.title);
	tags += AddTag("artist",	m.tags.author);
	tags += AddTag("album",		m.tags.album);
	tags += AddTag("date",		m.tags.date);
	if(track)
		tags += AddTag("track",	std::to_string(track));
	tags += AddTag("comment",	m.tags.CommentOrSamples());
	tags += '\0';
	return tags;
}
// 1..count or 0 if there is only one track
static size_t TrackNumber(const xmp_zxtune& zxtune, size_t index)
{
	return zxtune.input_modules.size() > 1 ? index + 1 : 0;
}
static std::string AddTags(const xmp_zxtune& zxtune)
{
	std::string tags;
	for(size_t i = 0; i < zxtune.input_modules.size(); ++i)
		tags += AddTags(zxtune.input_modules[i], TrackNumber(zxtune, i));
	return tags;
}
static char* xmp_string(const std::string& str)
{
	char* t = (char*)xmpfmisc->Alloc(str.length());
	if(!t)
		return NULL;
	memcpy(t, str.data(), str.length());
	return t;
}

// get file info
// return: the number of subsongs
static DWORD WINAPI ZXTUNE_GetFileInfo(const char* filename, XMPFILE file, float **length, char **tags)
{
	xmp_zxtune info;
	if(!info.open(filename, file, true))
		return 0;
	const DWORD subsongs = info.input_modules.size();
	if(length)
	{
		if(float* l = (float*)xmpfmisc->Alloc(sizeof(float)*subsongs)) // allocate array for length(s)
		{
			*length = l;
			for(const auto& m : info.input_modules)
				*l++ = (float)m.length;
		}
	}
	if(tags)
		*tags = xmp_string(AddTags(info));
	return subsongs;
}
static DWORD WINAPI ZXTUNE_GetSubSongs(float *length) // get number (and total length) of sub-songs (OPTIONAL)
{
	*length = (float)zxtune->length;
	return zxtune->input_modules.size();
}

// close the file
static void WINAPI ZXTUNE_Close()
{
	delete zxtune;
	zxtune = NULL;
}

static void UpdateTrackInfo()
{
	const xmp_zxtune::ModuleDesc& md = zxtune->current_desc();
	xmpfin->SetLength((float)md.length, TRUE); // set length
	xmpfin->UpdateTitle(NULL); // refresh
}

// open a file for playback
// return:  0=failed, 1=success, 2=success and XMPlay can close the file
static DWORD WINAPI ZXTUNE_Open(const char* filename, XMPFILE file)
{
	ZXTUNE_Close();
	zxtune = new xmp_zxtune;
	if(zxtune->open(filename, file))
	{
		UpdateTrackInfo();
		return 2;
	}
	ZXTUNE_Close();
	return 0;
}

// get the tags
// return NULL to delay the title update when there are no tags (use UpdateTitle to request update when ready)
static char* WINAPI ZXTUNE_GetTags()
{
	return xmp_string(AddTags(zxtune->current_desc(), TrackNumber(*zxtune, zxtune->current)));
}

// set the sample format (in=user chosen format, out=file format if different)
static void WINAPI ZXTUNE_SetFormat(XMPFORMAT* form)
{
	form->res = raw_bytes_per_sample;
	form->chan = raw_channels;
	form->rate = raw_sample_rate;
}

// limit the text to the specified size, don't leave a part of UTF-8 character at the end
static std::string Limit(const std::string& str, size_t max_size)
{
	if(str.length() <= max_size)
		return str;
	size_t size = max_size;
	while(size && (str[size] & 0xc0) == 0x80)
		--size;
	return str.substr(0, size);
}

// get the main panel info text
static void WINAPI ZXTUNE_GetInfoText(char* format, char* length)
{
	if(format)
	{
		// format details...
		strcpy(format, Limit(zxtune->current_desc().tags.title, 200).c_str());
	}
}

static std::string seconds_to_string(double _time)
{
	const int time = int(_time);
	char buf[32];
	if(time >= 60*60)
		sprintf(buf, "%d:%02d:%02d", time/(60*60), (time/60) % 60, time % 60);
	else
		sprintf(buf, "%02d:%02d", time/60, time % 60);
	return buf;
}

// info windows buffer is ~40K
enum { info_max_size = 32768, info_value_max_size = 8192 };

static char* AddInfo(char* buf, const char* name, const std::string& value)
{
	if(value.empty())
		return buf;
	return xmpfmisc->FormatInfoText(buf, name, Limit(value, info_value_max_size).c_str());
}

// get text for "General" info window
// separate headings and values with a tab (\t), end each line with a carriage-return (\r)
static void WINAPI ZXTUNE_GetGeneralInfo(char* buf)
{
	const xmp_zxtune::ModuleDesc& md = zxtune->current_desc();
	if(!zxtune->single_subsong && zxtune->input_modules.size() > 1)
		buf += sprintf(buf, "Subsongs\t%u\r", (unsigned)zxtune->input_modules.size());
	buf = AddInfo(buf, "Subname", md.subname);
	buf = AddInfo(buf, "Album", md.tags.album);
	buf = AddInfo(buf, "Date", md.tags.date);
	buf = AddInfo(buf, "Comment", md.tags.comment);
	buf = AddInfo(buf, "Tracker", md.tags.tool);
	buf = AddInfo(buf, "Platform", md.tags.platform);
	buf += sprintf(buf, "Player\t%s, %s\r", about_short, "xmp-zxtune");
	buf = AddInfo(buf, "Format", md.tags.type);
	buf += sprintf(buf, "Bit rate\t%d bps\r", md.bitrate);
	buf += sprintf(buf, "Sample rate\t%d hz\r", raw_sample_rate);
	buf += sprintf(buf, "Channels\t%d\r", raw_channels);
	buf += sprintf(buf, "Resolution\t%u bit\r", raw_bits_per_sample);
}

// get text for "Message" info window
// separate tag names and values with a tab (\t), and end each line with a carriage-return (\r)
static void WINAPI ZXTUNE_GetMessage(char* buf)
{
	const auto& modules = zxtune->input_modules;
	if(zxtune->single_subsong || modules.size() <= 1)
	{
		// names of samples often contain a message from the author
		const std::string samples = Limit(zxtune->current_desc().tags.samples, info_value_max_size);
		if(!samples.empty())
		{
			std::string text = "Samples\t";
			for(const char c : samples)
			{
				if(c == '\n')
					text += "\r\t";
				else
					text += c == '\t' ? ' ' : c;
			}
			strcpy(buf, (text + "\r").c_str());
		}
		return;
	}
	std::string text = "Subsongs";
	for(size_t i = 0; i < modules.size(); ++i)
	{
		std::string line = "\t";
		line += i == zxtune->current ? '>' : ' ';
		line += std::to_string(i + 1) + ". " + seconds_to_string(modules[i].length) + " " + Limit(modules[i].tags.title, 200) + "\r";
		if(text.length() + line.length() > info_max_size)
			break;
		text += line;
	}
	strcpy(buf, text.c_str());
}

// get some sample data, always floating-point
// count=number of floats to write (not bytes or samples)
// return number of floats written. if it's less than requested, playback is ended...
// so wait for more if there is more to come (use CheckCancel function to check if user wants to cancel)
static DWORD WINAPI ZXTUNE_Process(float* buffer, DWORD count)
{
	try
	{
		return zxtune->process(buffer, count);
	}
	catch(...)
	{
		return 0;
	}
}

// Get the seeking granularity in seconds
static double WINAPI ZXTUNE_GetGranularity()
{
	return 0.001; // seek in millisecond units
}

// Seek to a position (in granularity units)
// return the new position in seconds (-1 = failed)
static double WINAPI ZXTUNE_SetPosition(DWORD pos)
{
	try
	{
		if(pos&XMPIN_POS_SUBSONG)
		{
			zxtune->single_subsong = (pos&XMPIN_POS_SUBSONG1) != 0;
			if(!zxtune->seek_subsong(LOWORD(pos))) // seek to beginning of subsong
				return -1.0;
			UpdateTrackInfo();
			return 0.0;
		}
		const double pos_sec = pos*ZXTUNE_GetGranularity();
		if(zxtune->seek(pos_sec))
			return pos_sec;
	}
	catch(...)
	{
	}
	return -1.0;
}

static void WINAPI ZXTUNE_About(HWND win)
{
	MessageBox(win, about_text, about_short, MB_ICONINFORMATION | MB_OK);
}

// supported file extensions (description\0ext1/ext2/etc)
static const std::string& FileTypes()
{
	static const std::string file_types = []()
	{
		std::string res = "ZXTune";
		char separator = '\0';
		for(auto ext : ZXTune::SupportedExts())
		{
			std::transform(ext.begin(), ext.end(), ext.begin(), [](char c) { return c >= 'A' && c <= 'Z' ? char(c + 'a' - 'A') : c; });
			res += separator;
			res += ext;
			separator = '/';
		}
		return res;
	}();
	return file_types;
}

// plugin interface
static XMPIN xmpin =
{
	XMPIN_FLAG_OPTIONS, // only using XMPFILE
	"ZXTune", // shown in the options tree, the revision is in the About window
	NULL, // file extensions, see XMPIN_GetInterface
	ZXTUNE_About,
	NULL,
	ZXTUNE_CheckFile,
	ZXTUNE_GetFileInfo,
	ZXTUNE_Open,
	ZXTUNE_Close,
	NULL,
	ZXTUNE_SetFormat,
	ZXTUNE_GetTags,
	ZXTUNE_GetInfoText,
	ZXTUNE_GetGeneralInfo,
	ZXTUNE_GetMessage,
	ZXTUNE_SetPosition,
	ZXTUNE_GetGranularity,
	NULL, // GetBuffering only applies when using your own file routines
	ZXTUNE_Process,
	NULL, // WriteFile, see GetBuffering
	NULL, // don't have any "Samples"
	ZXTUNE_GetSubSongs,
	NULL,
	NULL, // GetDownloaded, see GetBuffering
	// no built-in vis
};

// get the plugin's XMPIN interface
XMPIN* WINAPI XMPIN_GetInterface(DWORD face, InterfaceProc faceproc)
{
	if (face!=XMPIN_FACE) { // unsupported version
		static int shownerror=0;
		if (face<XMPIN_FACE && !shownerror) {
			MessageBox(0,"The XMP-ZXTune plugin requires XMPlay 3.8 or above",0,MB_ICONEXCLAMATION);
			shownerror=1;
		}
		return NULL;
	}
	xmpfin=(XMPFUNC_IN*)faceproc(XMPFUNC_IN_FACE);
	xmpfmisc=(XMPFUNC_MISC*)faceproc(XMPFUNC_MISC_FACE);
	xmpffile=(XMPFUNC_FILE*)faceproc(XMPFUNC_FILE_FACE);
	LoadOptions((XMPFUNC_REGISTRY*)faceproc(XMPFUNC_REGISTRY_FACE));
	xmpin.Options = OptionsPageProc;
	xmpin.exts = FileTypes().c_str();
	return &xmpin;
}

BOOL WINAPI DllMain(HINSTANCE hDLL, DWORD reason, LPVOID reserved)
{
	switch (reason) {
		case DLL_PROCESS_ATTACH:
			DisableThreadLibraryCalls(hDLL);
			break;
	}
	return TRUE;
}
