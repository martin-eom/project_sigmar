#include <debug.h>

void debug(std::string text) {
	if(ddebug::_showDebugMessages) {
		std::cout << "[DEBUG:] " << text << "\n";
	}
}
