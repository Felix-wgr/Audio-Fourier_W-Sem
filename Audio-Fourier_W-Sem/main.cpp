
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

void readVal(float& val) {
    std::cout << val << "\n";
}

int main() {
   Controller controller;
   controller.createWindow();
   controller.initMenu();
   std::thread portThread(&Controller::startPort, &controller);
   SetThreadPriority(static_cast<HANDLE>(portThread.native_handle()), THREAD_PRIORITY_HIGHEST);
   portThread.detach();
   controller.menu.startMenu();
   if (controller.menu.startDecidingScreen()) {
	   controller.doFFT();
	   controller.graph();
   }
   else {
       std::cout << "Reset\n";
   }

   return 0;
}



