#include <base.h>

void EventManager::Post(Event* ev) {
	if(std::find(noPrint.begin(), noPrint.end(), ev->type)==noPrint.end()) {
		std::cout << " - posted " << ev->name << "\n";
	}
	for(auto listener : listeners) {
		//auto start = std::chrono::system_clock::now();
		listener->Notify(ev);
		//auto end = std::chrono::system_clock::now();
		//	times.at(std::distance(listeners.begin(), std::find(listeners.begin(), listeners.end(), listener))) += std::chrono::duration<double>(end - start).count();		

		//if(showTimes) {
		//	//std::cout << "######### EM TIMING ###########\n";
		//	for(auto time : times) {
		//		std::cout << time << "\n";
		//	}
		//	//std::cout << "###############################\n";
		//	showTimes = false;
		//}
	}
}
