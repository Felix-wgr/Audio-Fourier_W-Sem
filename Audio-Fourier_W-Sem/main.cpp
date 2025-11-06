
#include <iostream>
#include <portaudio.h>
#include <complex>
#include <string.h>
#include "transform.hpp"
#include "port.hpp"
#include "deviceList.hpp"
#include "view.hpp"
#include "controller.hpp"
#include "menu.hpp"
#include <thread>
#include <functional>
#include <Windows.h> 
#include "visual_storage.hpp"

int main() {
	while (true) {
		Controller controller;
		bool finished = false;
		bool everythingFinished = true;
		controller.createWindow();
		while (!finished) {
			controller.initController();
			controller.initMenu();
			std::thread portThread(&Controller::startPort, &controller);
			SetThreadPriority(static_cast<HANDLE>(portThread.native_handle()), THREAD_PRIORITY_HIGHEST);
			portThread.detach();
			controller.menu.startMenu();
			if (controller.menu.startDecidingScreen()) {
				finished = true;
			}
		}
		if (*(controller.portFinished)) {
			controller.doFourierTransform();
			everythingFinished = controller.graph();
		}
		if(everythingFinished) {
			break;
		}
	}
	return 0;
}