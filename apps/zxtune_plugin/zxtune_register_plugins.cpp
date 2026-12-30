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

#include <core/plugins/archives/plugins.h>
#include <core/plugins/players/plugins_list.h>
#include <core/plugins/player_plugins_registrator.h>
#include <core/plugins/archive_plugins_registrator.h>
#include <vector>
#include <algorithm>

namespace ZXTune
{

void RegisterArchivePlugins(ArchivePluginsRegistrator& registrator)
{
	//process raw container first
	RegisterRawContainer(registrator);
//	RegisterArchiveContainers(registrator);
	RegisterZXArchiveContainers(registrator);
	//process containers last
	RegisterMultitrackContainers(registrator);
//	RegisterZdataContainer(registrator);

//packed
	RegisterDepackPlugins(registrator);
	RegisterChiptunePackerPlugins(registrator);
	RegisterDecompilePlugins(registrator);
}

//non-filtered plugins list to display in preferences
static std::vector<PlayerPlugin::Ptr> player_plugins;
const std::vector<PlayerPlugin::Ptr>& PlayerPlugins() { return player_plugins; }
bool PlayerPluginEnabled(const PlayerPlugin::Ptr& pp); //should be implemented by the plugin

class PlayerPluginsFilter : public PlayerPluginsRegistrator
{
public:
	virtual void RegisterPlugin(PlayerPlugin::Ptr plugin)
	{
		player_plugins.push_back(plugin);
	}
	void Filter(PlayerPluginsRegistrator* plugins_filtered)
	{
		for(const auto& p : player_plugins)
		{
			if(PlayerPluginEnabled(p))
			{
				plugins_filtered->RegisterPlugin(p);
			}
		}
	}
};

// Files with several tracks are processed by separate plugins with the same ID as the player ones
class MultitrackPluginsFilter : public ArchivePluginsRegistrator
{
public:
	virtual void RegisterPlugin(ArchivePlugin::Ptr plugin)
	{
		plugins.push_back(plugin);
	}
	void Filter(ArchivePluginsRegistrator* plugins_filtered)
	{
		for(const auto& a : plugins)
		{
			const bool disabled = std::any_of(player_plugins.begin(), player_plugins.end(),
				[&a](const PlayerPlugin::Ptr& p) { return p->Id() == a->Id() && !PlayerPluginEnabled(p); });
			if(!disabled)
				plugins_filtered->RegisterPlugin(a);
		}
	}
private:
	std::vector<ArchivePlugin::Ptr> plugins;
};

void RegisterAYMPlugins(PlayerPluginsRegistrator& players);
void RegisterDACPlugins(PlayerPluginsRegistrator& players);
void RegisterTFMPlugins(PlayerPluginsRegistrator& players);
void RegisterCOPSupport(PlayerPluginsRegistrator& players);
void RegisterXMPPlugins(PlayerPluginsRegistrator& players);
void RegisterSIDPlugins(PlayerPluginsRegistrator& players, ArchivePluginsRegistrator& archives);
void RegisterSPCSupport(PlayerPluginsRegistrator& players);
void RegisterMTCSupport(PlayerPluginsRegistrator& players);
void RegisterGMEPlugins(PlayerPluginsRegistrator& players, ArchivePluginsRegistrator& archives);
void RegisterXSFPlugins(PlayerPluginsRegistrator& players);
void RegisterASAPPlugins(PlayerPluginsRegistrator& players, ArchivePluginsRegistrator& archives);
void RegisterVGMPlugins(PlayerPluginsRegistrator& players);
void RegisterMPTPlugins(PlayerPluginsRegistrator& players);
//void RegisterVGMStreamPlugins(PlayerPluginsRegistrator& players, ArchivePluginsRegistrator& archives);

void RegisterPlayerPlugins(PlayerPluginsRegistrator& players, ArchivePluginsRegistrator& archives)
{
	PlayerPluginsFilter ppf;
	MultitrackPluginsFilter mpf;
	RegisterAYMPlugins(ppf);
	RegisterDACPlugins(ppf);
	RegisterTFMPlugins(ppf);
	RegisterCOPSupport(ppf);
	RegisterXMPPlugins(ppf);
	RegisterSPCSupport(ppf);
	RegisterMTCSupport(ppf);
	RegisterXSFPlugins(ppf);
	RegisterVGMPlugins(ppf);
	RegisterMPTPlugins(ppf);
	RegisterSIDPlugins(ppf, mpf);
	RegisterGMEPlugins(ppf, mpf);
	RegisterASAPPlugins(ppf, mpf);
//	RegisterVGMStreamPlugins(ppf, archives);
	
	ppf.Filter(&players);
	mpf.Filter(&archives);
	std::stable_sort(player_plugins.begin(), player_plugins.end(),
		[](const PlayerPlugin::Ptr& p1, const PlayerPlugin::Ptr& p2)
		{
			return p1->Id() < p2->Id();
		}
	);
}

}
//namespace ZXTune
