#pragma once
// (13.92) The controllers that are connected, with their models, and which one is being pressed. The first call starts a thread that listens to Windows (raw input: only looked at, nothing is
// taken away from a game). It also works while RE7 is in front.
#include <vector>

#include "local_pads.hpp"

namespace re7mp {
std::vector<PadSeen> seen_pads();
}
