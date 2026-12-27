/*
ZXTune foobar2000 decoder component by djdron (C) 2013 - 2020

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

#include <zxtune_plugin/zxtune_file_types.h>

static const std::string& SupportedExtsStr()
{
	static const auto supported_exts = []()
	{
		std::string res;
		for(auto& p : ZXTune::SupportedExts())
		{
			if(!res.empty())
				res += ";";
			res += "*.";
			res += p;
		}
		return res;
	}();
	return supported_exts;
}

class input_file_type_zxtune : public service_impl_single_t<input_file_type>
{
public:
	virtual unsigned get_count() override { return 1; }
	virtual bool get_name(unsigned idx, pfc::string_base& out) override
	{
		if(idx != 0)
			return false;
		out = "ZXTune Audio Files";
		return true;
	}
	virtual bool get_mask(unsigned idx, pfc::string_base& out) override
	{
		if(idx != 0)
			return false;
		out = SupportedExtsStr().c_str();
		return true;
	}
	virtual bool is_associatable(unsigned idx) override { return true; }
};
static input_file_type_zxtune ft_zxtune;
static service_factory_single_ref_t<input_file_type_zxtune> g_filetype_service(ft_zxtune);
