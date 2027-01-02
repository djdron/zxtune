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

#pragma once

#include <binary/container.h>

#include <map>
#include <string>

// Additional files (e.g. libraries of minigsf) used by several files of the same folder or archive,
// so they are not extracted for every track. Works only for the current thread and only while the object exists.
class FilesCache
{
public:
	FilesCache() : previous(current) { current = this; }
	~FilesCache() { current = previous; }
	FilesCache(const FilesCache&) = delete;
	FilesCache& operator=(const FilesCache&) = delete;

	static FilesCache* Current() { return current; }

	Binary::Container::Ptr Find(const std::string& _dir, const std::string& name)
	{
		// only the last folder is kept
		if(dir != _dir)
		{
			files.clear();
			dir = _dir;
		}
		const auto it = files.find(name);
		return it != files.end() ? it->second : Binary::Container::Ptr();
	}
	// should be called after Find with the same dir
	void Add(const std::string& name, Binary::Container::Ptr data) { files[name] = data; }

private:
	static inline thread_local FilesCache* current = nullptr;
	FilesCache* const previous;
	std::string dir;
	std::map<std::string, Binary::Container::Ptr> files;
};
