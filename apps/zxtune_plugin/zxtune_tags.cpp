/*
ZXTune player plugins common code by djdron (C) 2013 - 2026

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

#include "zxtune_tags.h"

#include <module/attributes.h>

#include <algorithm>
#include <iterator>
#include <utility>

namespace ZXTune
{

enum { samples_max_size = 1024 };

static std::string FindString(const Parameters::Accessor& props, StringView name)
{
	std::string value;
	Parameters::FindValue(props, name, value);
	return value;
}

// "Program" is the name of the game for these formats and the name of the tracker for the rest
static bool IsGameRip(const std::string& type)
{
	static const char* types[] =
	{
		"SPC", "GBS", "NSF", "NSFE", "HES", "KSS", "KSSX", "GYM", "VGM", "S98",
		"PSF", "PSF2", "USF", "GSF", "2SF", "NCSF", "SSF", "DSF",
	};
	return std::find(std::begin(types), std::end(types), type) != std::end(types);
}

// "2001-08-03T18:59:28" -> "2001-08-03", "31/12/2009" -> "2009-12-31", "12/2009" -> "2009-12"
static std::string NormalizeDate(const std::string& date)
{
	std::string mask = date;
	for(auto& c : mask)
	{
		if(c >= '0' && c <= '9')
			c = '0';
	}
	if(mask.compare(0, 11, "0000-00-00T") == 0)
		return date.substr(0, 10);
	if(mask == "00/00/0000")
	{
		std::string day = date.substr(0, 2);
		std::string month = date.substr(3, 2);
		if(month > "12") // month is the first one
			std::swap(day, month);
		return date.substr(6) + "-" + month + "-" + day;
	}
	if(mask == "00/0000")
		return date.substr(3) + "-" + date.substr(0, 2);
	return date;
}

static std::string RemoveEmptyLines(const std::string& text)
{
	std::string res;
	for(size_t pos = 0; pos < text.length();)
	{
		const size_t end = std::min(text.find_first_of("\r\n", pos), text.length());
		const std::string line = text.substr(pos, end - pos);
		const size_t last = line.find_last_not_of(" \t");
		if(last != std::string::npos)
		{
			if(!res.empty())
				res += '\n';
			res += line.substr(0, last + 1);
		}
		pos = end + 1;
	}
	return res;
}

// keep only whole lines
static std::string LimitLines(const std::string& text, size_t max_size)
{
	if(text.length() <= max_size)
		return text;
	const size_t end = text.rfind('\n', max_size);
	return end != std::string::npos ? text.substr(0, end) : std::string();
}

std::string Tags::CommentOrSamples() const
{
	return !comment.empty() ? comment : LimitLines(samples, samples_max_size);
}

Tags ReadTags(const Parameters::Accessor& props)
{
	Tags tags;
	tags.type = FindString(props, Module::ATTR_TYPE);
	tags.title = FindString(props, Module::ATTR_TITLE);
	tags.author = FindString(props, Module::ATTR_AUTHOR);
	tags.date = NormalizeDate(FindString(props, Module::ATTR_DATE));
	tags.comment = FindString(props, Module::ATTR_COMMENT);
	tags.samples = RemoveEmptyLines(FindString(props, Module::ATTR_STRINGS));
	tags.platform = FindString(props, Module::ATTR_PLATFORM);
	if(tags.platform.empty())
		tags.platform = FindString(props, Module::ATTR_COMPUTER);
	(IsGameRip(tags.type) ? tags.album : tags.tool) = FindString(props, Module::ATTR_PROGRAM);
	return tags;
}

}
//namespace ZXTune
