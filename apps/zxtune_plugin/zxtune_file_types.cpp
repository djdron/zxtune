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

#include "zxtune_file_types.h"

#include <core/plugins/player_plugin.h>
#include <algorithm>

namespace ZXTune
{

static const char* containers_exts[] =
{
	"TRD",
	"SCL",
	"HRP",
	"SZX",
	"$B",
	"$C",
	"$M",
	"FDI",
	"DSQ",
	"MSP",
	"TRS",
	"LZS",
	"PCD",
	"HRM",
	"CC3",
	"CC4",
	"CC4PLUS",
	"ESV",
	"GAM",
	"GAMPLUS",
	"LOGO1",
	"BIN",
	"TLZ",
	"TLZP",
	"P",
	"TD0",
	"Z80",
	"SNA",
};

const std::vector<std::string>& SupportedExts()
{
	static const auto supported_exts = []()
	{
		std::vector<std::string> res;
		auto Add = [&res](const std::string& id)
		{
			if(id == "TXT")
				return;
			if(std::find(res.begin(), res.end(), id) == res.end())
				res.push_back(id);
		};
		for(auto p : PlayerPlugin::Enumerate())
		{
			std::string id(p->Id());
			Add(id);
			if(id == "AY")
				Add("EMUL");
			else if(id == "OKT")
				Add("OKTA");
			else if(id == "IT")
				Add("MPTM");
			else if(id == "MOD")
			{
				Add("MTN");
				Add("PT36");
				Add("ADSC");
			}
			else if(id == "MED")
			{
				Add("MMD0");
				Add("MMD1");
				Add("MMD2");
				Add("MMD3");
			}
			else if(id == "DBM")
				Add("DIGI");
			else if(id == "FC")
				Add("SMOD");
			else if(id == "SFX")
				Add("MMS");
			else if(id == "TXT")
				Add("VT2");
			else if(id == "VGM")
				Add("VGZ");
			else if(id == "SID")
				Add("RSID");
			else if(id == "STP")
				Add("STP2");
			else if(id == "ST1")
				Add("ST11");
			else if(id == "STC")
				Add("ST13");
			else if(id == "DSYM")
				Add("DSYN");
			else if(id == "S3M")
				Add("AS3M");
			//files with shared data stored in *lib near them
			else if(id == "PSF" || id == "PSF2" || id == "USF" || id == "GSF" || id == "2SF" || id == "NCSF" || id == "SSF" || id == "DSF")
				Add("MINI" + id);
		}
		if(res.empty())
			return res;
		for(auto ext : containers_exts)
		{
			Add(ext);
		}
		return res;
	}();
	return supported_exts;
}

}
//namespace ZXTune
