#pragma once

// Should be implemented by the plugin

#include <parameters/accessor.h>
#include <parameters/visitor.h>

namespace ZXTune
{

// Options used while opening modules (default duration)
Parameters::Accessor::Ptr CreateOptionsAccessor();

// Snapshot of options used for playback
void GetPlaybackOptions(Parameters::Visitor& visitor);

// Percents: 100 - original sound, 0 - mono
int GetStereoSeparation();

}
//namespace ZXTune
