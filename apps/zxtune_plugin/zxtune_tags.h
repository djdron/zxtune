#pragma once

#include <string>
#include <vector>

namespace ZXTune
{

// Uppercased extensions of all the supported files
const std::vector<std::string>& SupportedExts();

}
//namespace ZXTune
#pragma once

#include <parameters/accessor.h>

#include <string>

namespace ZXTune
{

// Information about the module, sorted out by its meaning
struct Tags
{
	std::string type;		// id of the format
	std::string title;
	std::string author;
	std::string album;		// name of the game
	std::string date;		// YYYY[-MM[-DD]] if the format is known
	std::string comment;
	std::string samples;	// names of samples and instruments without empty lines
	std::string tool;		// tracker
	std::string platform;

	// Comment of the module or names of samples if there is no one, size is limited
	std::string CommentOrSamples() const;
};

Tags ReadTags(const Parameters::Accessor& props);

}
//namespace ZXTune
