#ifndef DEBUG
#define DEBUG

#include <iostream>
#include <string>

namespace ddebug {
	inline bool _showDebugMessages = false;
	inline bool _showDebugGraphics = false;
}

void debug(std::string text);

#endif