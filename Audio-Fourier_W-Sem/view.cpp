#include "view.hpp"
#include "inputTextField.hpp"
#include <string>
#include <SFML/Graphics.hpp>
#include <complex>
#include <cmath>
#include <unordered_map>
#include <stdexcept>
#include <algorithm>
#include "textField.hpp"
#include "menu.hpp"
#include <sstream>
#include <iomanip>

View::View() {}
View::~View() {}
View& View::Get() {
	return View::instance;
}

sf::RenderWindow* View::window = nullptr;
View View::instance;
unsigned short View::height;
unsigned short View::width;
unsigned short View::samplingFrequency;
unsigned short View::yMid;
unsigned short View::xStart;
unsigned int View::maxViewCountNorm;
unsigned int View::maxViewCountTrans;
unsigned int View::ViewCountRestTrans;
unsigned int View::transformFunLength;
unsigned int View::pointsPerLine;
float View::lineWidth;
float View::xAxisDisToBottom;
float View::pointWidth;
float View::frequencyBin;
float View::lineDis;

bool View::graphFinished;

std::unordered_map<std::string, bool> View::action;
InputTextField<float> View::button;


void View::init(sf::RenderWindow& window, unsigned short samplingFrequency) {
	View::window = &window;
	View::height = std::abs((short)window.getSize().y);
	View::width = std::abs((short)window.getSize().x);
	View::samplingFrequency = samplingFrequency;

	View::yMid = std::ceil(float(View::height / 2));
	View::xStart = (short)(View::width * 0.1);

	View::pointsPerLine = 10;
	View::lineWidth = 1.f;
	View::pointWidth = 2.f;
	View::lineDis = (float)pointsPerLine * pointWidth;
	View::xAxisDisToBottom = 0.9f;
	View::graphFinished = true;
}

void View::clean(){
	delete window;
}

std::vector<float> View::findAmplitude(std::complex<float>** transformFun, unsigned int functionTransLength, unsigned short channelCount) {
	std::vector<float> amplitudeTransform(channelCount);
	std::vector<float> currentAmplitudeTransform(channelCount);
	
	for (int i = 0; i < channelCount; ++i) {
		amplitudeTransform[i] = 0.f;
		currentAmplitudeTransform[i] = 0.f;
	}

	for (int i = 0; i < channelCount; ++i) {
		for (int j = 0; j < functionTransLength; ++j) {
			currentAmplitudeTransform[i] = std::abs(transformFun[i][j]);
			if (currentAmplitudeTransform[i] > amplitudeTransform[i]) {
				amplitudeTransform[i] = currentAmplitudeTransform[i];
			}
		}
	}
	return amplitudeTransform;
}

std::string View::formatToSigFigs(float value, size_t count) {
	std::stringstream ss;
	ss << std::setprecision(count) << value;
	return ss.str();
}

sf::Vector2f View::coordinateToPixel(float x, float y, mode currMode, int viewCount) {
	sf::Vector2f returnVal;
	float newXCoord;
	float newYCoord;
	newXCoord = (float)x * View::pointWidth;
	if (currMode == normal) {
		if (viewCount == 0) {
			newXCoord += View::xStart;
		}
		newYCoord = View::yMid - y;
	}else {
		newXCoord += View::xStart;
		newYCoord = (float)View::height * View::xAxisDisToBottom - y;
	}
	returnVal = { newXCoord, newYCoord };
	return returnVal;
}

unsigned int View::frequencyToPoint(float frequency) {
	int pos = std::floor(frequency / View::frequencyBin);
	if (pos > View::transformFunLength) {
		/*std::cout << "Position: " << pos << "\tTransform Length: " << View::transformFunLength << "\tFrequenz: " << frequency << "\tFrequenzBin: " << View::frequencyBin << std::endl;
		throw std::runtime_error("Too large Frequency");*/
		pos = View::transformFunLength - 1;
	}
	return pos;
}

void View::drawCoordinateSystem(mode currMode, int viewCount, int functionTransLength) {
	View::yMid = std::ceil(float(View::height / 2));
	View::xStart = (short)(View::width * 0.1);

	float factorScaleLength = 0.0125f;	

	sf::RectangleShape xAxis({ (float)(View::width-View::xStart),View::lineWidth});
	sf::RectangleShape yAxis({View::lineWidth, (float)(View::height)});
	sf::RectangleShape xScale;
	sf::RectangleShape yScale;
	sf::RectangleShape xGrid;
	sf::RectangleShape yGrid;
	
	if (currMode == normal) {
			xAxis.setPosition({ (float)View::xStart,(float)View::yMid });
			xAxis.setFillColor(sf::Color::Black);
			yAxis.setPosition({ (float)View::xStart, 0.f });
			yAxis.setFillColor(sf::Color::Black);
		if (viewCount > 0) {
			yAxis.setSize({ 0.f,0.f });
			xAxis.setSize({ (float)View::width, View::lineWidth });
			xAxis.setPosition({ 0.f, (float)yMid });
		}
	}else {
		for (int i = 0; i < (int)(View::width / lineDis); ++i) {
			xScale.setSize({ View::lineWidth , (float)window->getSize().y });
			xScale.setFillColor(sf::Color(180, 200, 255));
			xScale.setPosition({ (float)(View::xStart + i * View::lineDis), 0.f });
			window->draw(xScale);

			if (i % 5 == 0) {
				xGrid.setSize({ lineWidth * 2.f , (float)(factorScaleLength * window->getSize().y) });
				xGrid.setFillColor(sf::Color::Black);
				xGrid.setPosition({ (float)(View::xStart + i * View::lineDis), (float)(View::height * View::xAxisDisToBottom )});
				window->draw(xGrid);
			}
		}
		for (int i = 0; i < (int)(View::height / View::lineDis); ++i) {
			yScale.setSize({(float)window->getSize().x - xStart,lineWidth});
			yScale.setFillColor(sf::Color(180, 200, 255));
			yScale.setPosition({(float)xStart, (float)(View::height * View::xAxisDisToBottom) - i * View::lineDis});
			window->draw(yScale);

			/*yGrid.setSize({ (float)(factorScaleLength * window->getSize().y), View::lineWidth});
			yGrid.setFillColor(sf::Color::Black);
			yGrid.setPosition({ (float)(View::xStart-(factorScaleLength*window->getSize().y/2)),(float)(View::height * View::xAxisDisToBottom - i * View::lineDis) });
			window->draw(yGrid);*/
		}
		xAxis.setSize({(float)View::width, View::lineWidth});
		xAxis.setPosition({ 0.f,(float)(View::height * View::xAxisDisToBottom)});
		xAxis.setFillColor(sf::Color::Black);
		yAxis.setPosition({ (float)View::xStart, 0.f });
		yAxis.setFillColor(sf::Color::Black);
		
	}
	window->draw(xAxis);
	window->draw(yAxis);
}

float View::getAverage(std::complex<float>*& arr, int start, int end) {
	std::complex<float> sum(0, 0);
	if (start > end) {
		std::runtime_error("Start index > end index");
	}

	if (start == end) {
		if (start >= 0 && start < View::transformFunLength) {
			return std::abs(arr[start]);
		}
		return 0.f; 
	}

	for (int i = start; i < end; ++i) {
		if (i >= 0 && i < View::transformFunLength) {
			sum += arr[i];
		}
	}

	float numElements = (float)(end - start);
	return (std::abs(sum) / numElements);
}

float View::getMaxAmplitude(std::complex<float>*& arr, int start, int end) {
	if (start > end) {
		throw std::runtime_error("Start index > end index in getMaxAmplitude");
	}

	if (start == end) {
		if (start >= 0 && start < View::transformFunLength) {
			return std::abs(arr[start]); 
		}
		return 0.f; 
	}

	float maxVal = 0.f; 
	for (int i = start; i < end; ++i) {
		if (i >= 0 && i < View::transformFunLength) { 
			float currentVal = std::abs(arr[i]);
			if (currentVal > maxVal) {
				maxVal = currentVal; 
			}
		}
	}
	return maxVal;
}

float View::getMedian(std::complex<float>*& arr, int start, int end) {
	if (start > end) {
		throw std::runtime_error("Start index > end index in getMedian");
	}
	if (start == end) {
		if (start >= 0 && start < View::transformFunLength) {
			return std::abs(arr[start]);
		}
		return 0.f;
	}
	std::vector<float> amplitudes;
	amplitudes.reserve(end - start); 
	for (int i = start; i < end; ++i) {
		if (i >= 0 && i < View::transformFunLength) {
			amplitudes.push_back(std::abs(arr[i]));
		}
	}

	if (amplitudes.empty()) {
		return 0.f; 
	}

	size_t mid_index = amplitudes.size() / 2;
	std::nth_element(amplitudes.begin(), amplitudes.begin() + mid_index, amplitudes.end());

	return amplitudes[mid_index];
}

float View::getPosMax(std::complex<float>*& arr, int start, int end) {
	int pos = -1;
	float maxVal = -1.f;
	float currentVal;
	if(end > View::transformFunLength) {
		end = View::transformFunLength;
	}
	for (int i = start; i < end; ++i) {
		currentVal = std::abs(arr[i]);
		if (currentVal > maxVal) {
			maxVal = currentVal;
			pos = i;
		}
	}
	if (start > end) {
		std::runtime_error("Start index is greater than end index in getMax function");
	}
	if(pos == -1) {
		throw std::runtime_error("No maximum found in getMax function");
	}
	float returnVal = static_cast<float>(pos) * samplingFrequency / transformFunLength;
	return returnVal;
}

void View::drawPoints(mode currMode, int viewCount, int currChannel, float** originalFun, std::complex<float>** transformFun, float amplTransform, float binWidth) {
	float ratioNorm = (float)(View::height * 0.9);
	float ratioTrans = (float)(View::height * xAxisDisToBottom / amplTransform);
	int dotsPerWindow = View::width/View::pointWidth;
	int dotsPerCutWindow = (View::width - View::xStart) / View::pointWidth;
	int currDis;
	int start = xStart;
	sf::RectangleShape point({ 2.f, 2.f });
	sf::Font font;
	if (!font.openFromFile("C:\\Windows\\Fonts\\Arial.ttf")) {
		throw std::runtime_error("Font could not be loaded");
	}
	sf::Text text(font);
	text.setCharacterSize(20);
	text.setFillColor(sf::Color::Black);
	
	if (currMode == normal) {
		viewCount == 0 ? currDis = 0 : currDis = dotsPerCutWindow/View::pointWidth + dotsPerWindow* (viewCount-1)/View::pointWidth;
		if (viewCount != 0) {
			start = 0;
		}
		for (long i = 0; i < dotsPerWindow; ++i) {
			point.setPosition(View::coordinateToPixel((float)i, originalFun[currChannel][i+currDis]*ratioNorm, normal, viewCount));
			point.setFillColor(sf::Color::Red);
			window->draw(point);
		}
	}else{
		viewCount == 0 ? currDis = 0 : currDis = (int)((View::width-View::xStart)/View::lineDis * viewCount);
		if (viewCount != 0) {
			start = 0;
		}
		float currTransAmplitude;
		float yCoord;
		//double frequencyBefore = static_cast<double>(currDis);
		double currentFrequency;
		double betweenFrequency = static_cast<double>(binWidth)/View::pointsPerLine;
		int restPoints = static_cast<int>(std::round(View::width - View::xStart)) % static_cast<int>(std::round(View::lineDis)) / static_cast<int>(std::round(View::pointWidth));
		int lastIndex;
		for (int i = 0; i < ((View::width - View::xStart) / View::lineDis); ++i) {
			currentFrequency = static_cast<double>(binWidth) * i + static_cast<double>(currDis);
			currTransAmplitude = std::abs(transformFun[currChannel][frequencyToPoint(currentFrequency)]);
			sf::Vector2f currPos = View::coordinateToPixel(static_cast<float>(i * static_cast<double>(View::lineDis) / static_cast<double>(pointWidth)), currTransAmplitude * ratioTrans, transform, viewCount);
			point.setPosition(currPos);
			point.setSize({ pointWidth, View::height * xAxisDisToBottom - currPos.y });
			point.setFillColor(sf::Color(220, 20, 60));
			window->draw(point);
			for (int j = 0; j < View::pointsPerLine; ++j) {
				if(i == std::floor((View::width - View::xStart) / View::lineDis) && j >= restPoints) {
					break;
				}
				/*int beginPoint = frequencyToPoint(static_cast<float>(frequencyBefore + betweenFrequency * j));
				int endPoint = frequencyToPoint(static_cast<float>(frequencyBefore + betweenFrequency * (j + 1)));*/

				int beginPoint = frequencyToPoint(static_cast<float>(currentFrequency + betweenFrequency * j));
				int endPoint = frequencyToPoint(static_cast<float>(currentFrequency + betweenFrequency * (j + 1)));

				currTransAmplitude = getMaxAmplitude(transformFun[currChannel], beginPoint, endPoint);

				sf::Vector2f currPos = View::coordinateToPixel(static_cast<float>(i * static_cast<double>(View::lineDis) / static_cast<double>(pointWidth) + j), currTransAmplitude * ratioTrans, transform, viewCount);
				point.setPosition(currPos);
				point.setSize({ pointWidth, View::height * xAxisDisToBottom - currPos.y });
				point.setFillColor(sf::Color(220, 20, 60));
				window->draw(point);

			}
			if (i % 5 == 0) {
				sf::String frequencyText = formatToSigFigs(currentFrequency,5);
				text.setString(frequencyText);
				text.setPosition(coordinateToPixel((float)i * View::lineDis / pointWidth, View::height * (View::xAxisDisToBottom-1.f) + View::height* (1.f-View::xAxisDisToBottom)/2.f, transform, viewCount));
				window->draw(text);
			}
			//frequencyBefore = currentFrequency;
		}
		
		/*for (long i = 0; i < dotsPerCutWindow; ++i) {
			currTransAmplitude = std::abs(transformFun[currChannel][i+currDis]);
			sf::Vector2f currPos = View::coordinateToPixel((float)(i), currTransAmplitude*ratioTrans, transform, viewCount);
			point.setPosition(currPos);
			point.setSize({ 2.f, View::height*xAxisDisToBottom - currPos.y});
			point.setFillColor(sf::Color(220, 20, 60));
			window->draw(point);
		}*/
	}
}

bool View::checkMouseEvents() {
	if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
		sf::Vector2i mousePos = sf::Mouse::getPosition(*window);
		sf::RectangleShape up = button.getUpZone();
		sf::RectangleShape down = button.getDownZone();
		if(mousePos.x >= 0.05f * xStart && mousePos.x <= 0.05f * xStart + xStart * (1.f - 2.f * 0.05f) && mousePos.y >= View::height * xAxisDisToBottom - 0.05f * xStart - (1.f - xAxisDisToBottom) * View::height - 2.f * 0.05f * xStart && mousePos.y <= View::height * xAxisDisToBottom - 0.05f * xStart) {
			graphFinished = false;
			window->close();
			std::cout << "Graph closed by mouse click\n";
			return false;
		}
		if (mousePos.x >= button.getWritingZone().getPosition().x && mousePos.x <= (button.getWritingZone().getPosition().x + button.getWritingZone().getSize().x) && mousePos.y >= button.getWritingZone().getPosition().y && mousePos.y <= (button.getWritingZone().getPosition().y + button.getWritingZone().getSize().y)) {
			action["isWriting"] = true;
		}
		else {
			if (mousePos.x >= up.getPosition().x && mousePos.x <= (up.getPosition().x + up.getSize().x) && mousePos.y >= up.getPosition().y && mousePos.y <= (up.getPosition().y + up.getSize().y)) {
				button.up();
				action["mousePressed"] = true;
			}
			else {
				if (mousePos.x >= down.getPosition().x && mousePos.x <= (down.getPosition().x + down.getSize().x) && mousePos.y >= down.getPosition().y && mousePos.y <= (down.getPosition().y + down.getSize().y)) {
					button.down();
					action["mousePressed"] = true;
				}
			}
			action["isWriting"] = false;
		}
		action["hasWritten"] = false;
	}
	return true;
}

bool View::checkEvents(std::string& buttonInput) {
	while (const std::optional event = window->pollEvent()) {
		if (event->is<sf::Event::Closed>()) {
			window->close();
			return false;
		}
		else if (event->is<sf::Event::Resized>()) {
			sf::View view(sf::FloatRect({ 0.f, 0.f }, sf::Vector2f(window->getSize()))); //1. Parameter gibt Position an
			sf::Vector2u newSize = window->getSize();
			width = newSize.x;
			height = newSize.y;
			window->setView(view);
		}
		//if (action["isWriting"]) {
			if (const auto* textEntered = event->getIf<sf::Event::TextEntered>()) {
				if (textEntered->unicode < 128) {
					//std::cout << "Char typed: " << static_cast<char>(textEntered->unicode) << std::endl;
					if (textEntered->unicode == '\n') {
						action["isWriting"] = false;
						action["hasWritten"] = false;
					}
					if (textEntered->unicode == '\b') {
						if (!buttonInput.empty()) {
							buttonInput.pop_back();
							action["hasWritten"] = true;
						}
					}
					if (std::isdigit(static_cast<char>(textEntered->unicode))) {
						buttonInput += static_cast<char>(textEntered->unicode);
						action["hasWritten"] = true;
					}
					if ((textEntered->unicode == '.' || textEntered->unicode == ',') && !action["dotPressed"] && !(buttonInput == "")) {
						buttonInput += '.';
						action["hasWritten"] = true;
						action["dotPressed"] = true;
					}
				}
			}
		//}
	}
	return true;
}

bool View::illustrate(float** originalFun, std::complex<float>** transformFun, unsigned long functionNormLength, unsigned int functionTransLength, unsigned short channelCount) {
	if (!window) {
		throw std::runtime_error("Window not initialized");
	}
	window->setActive(true);
	mode currentMode = normal;
	unsigned int currentChannel = 0;
	std::vector<float> amplTransform= findAmplitude(transformFun,  functionTransLength, channelCount);
	unsigned int currentViewCount = 0;

	maxViewCountNorm = std::floor( (functionNormLength * pointWidth-(View::width-View::xStart)) / (View::width) );
	maxViewCountTrans= std::floor( (functionTransLength * pointWidth) / (View::width-View::xStart) );
	ViewCountRestTrans = functionTransLength - (maxViewCountTrans * (View::width-View::xStart)/2);

	View::frequencyBin = View::samplingFrequency / (float)functionTransLength;
	View::transformFunLength = functionTransLength;
	std::cout << View::frequencyBin << std::endl;

	action["isWriting"] = false;
	action["dotPressed"] = false;
	action["keyPressed"] = false;
	action["mousePressed"] = false;
	action["hasWritten"] = false;

	View::pointsPerLine = 10; // Anzahl der Punkte, die pro Linie gezeichnet werden sollen
	View::frequencyBin = View::samplingFrequency/(float)functionTransLength;

	sf::Color primaryColor(150, 150, 150);
	sf::Color secondaryColor(113, 113, 111);
	sf::Color thirdColor(190, 190, 190);
	
	InputTextField<float> button_buffer("Bin", View::frequencyBin * View::pointsPerLine, 2.f, *window, primaryColor, secondaryColor);
	button = button_buffer;
	std::string buttonInput;
	float buttonInputNum;

	float domHumanFreq = getPosMax(transformFun[0], frequencyToPoint(80), frequencyToPoint(16000));
	float domFreq = getPosMax(transformFun[0], 0, functionTransLength / 2);
	float heightTextBox = 0.1f;
	TextField mostDominantFrequencyHuman("Dom. Human Freq.", domHumanFreq, *window, primaryColor, thirdColor);
	TextField mostDominantFrequency("Dominant Freq.", domFreq, *window, primaryColor, thirdColor);
	TextButton resetButton(*window, "Reset", sf::Color::White, sf::Color::Black);
	TextButton unitButton(*window, " Frequency \n in Hertz", sf::Color::Transparent, sf::Color::Red);
	float buttonDis = 0.05f;
	float textButtonHeight;

	while (window->isOpen()) {
		action["isWriting"] = false;
		action["dotPressed"] = false;
		action["keyPressed"] = false;
		action["mousePressed"] = false;

		if (currentMode == transform) {
			button.setMaxValue(10 * pointWidth * functionTransLength / (View::width - View::xStart));
		}

		if (currentMode == transform) {
			if(!View::checkEvents(buttonInput) || !View::checkMouseEvents()) {
				return graphFinished;
			}
		}
		else {
			if (!View::checkEvents(buttonInput)) {
				return graphFinished;
			}
		}


		if (action["hasWritten"]) {
			try {
				buttonInputNum = std::stof(buttonInput);
			}
			catch (const std::invalid_argument& e) {
				std::cerr << "Invalid input: " << buttonInput << std::endl;
			}
			catch (const std::out_of_range& e) {
				std::cerr << "Input out of range: " << buttonInput << std::endl;
			}
			float x = View::samplingFrequency / (View::width - View::xStart) / View::pointWidth;
			button.setMaxValue(View::samplingFrequency / ((View::width - View::xStart) / View::pointWidth));
			button.setValue(buttonInputNum);
		}

		if (!action["hasWritten"] && !action["isWriting"]) {
			buttonInput = "";
			action["dotPressed"] = false;
		}

		//Pfeiltasten

		if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) {
			if (currentViewCount > 0) {
				currentViewCount--;
				action["keyPressed"] = true;
			}
		}
		else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) {
			if (currentMode == normal) {
				if (currentViewCount < maxViewCountNorm) {
					currentViewCount++;
					action["keyPressed"] = true;
				}
				else {
					std::cout << "Limit reached! No more data to display." << std::endl;
				}
			}
			else {
				if (currentViewCount < maxViewCountTrans) {
					currentViewCount++;
					action["keyPressed"] = true;
				}
				else {
					std::cout << "Limit reached! No more data to display." << std::endl;
				}
			}
		}
		else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) {
			currentMode = normal;
			currentViewCount = 0;
		}
		else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) {
			currentMode = transform;
			currentViewCount = 0;
		}
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RShift) && currentMode == transform) {
			if (currentChannel < channelCount - 1) {
				currentChannel++;
				action["mousePressed"] = true;
			}
			std::cout << "Channel: " << currentChannel << "\n";
		}
		else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift) && currentMode == transform) {
			if (currentChannel > 0) {
				currentChannel--;
				action["mousePressed"] = true;
			}
			std::cout << "Channel: " << currentChannel << "\n";
		}

		//Zeichnen

		window->clear(sf::Color::White);

		if (currentMode == transform) {
			sf::RectangleShape sideBar({ (float)View::xStart, (float)View::height });
			sideBar.setPosition({ 0.f, 0.f });
			sideBar.setFillColor(sf::Color(230, 230, 230));
			window->draw(sideBar);
		}

		drawCoordinateSystem(currentMode, currentViewCount, functionTransLength);
		if (currentMode == transform) {
			textButtonHeight = (1.f - xAxisDisToBottom) * View::height - 2.f * buttonDis * xStart;
			unitButton.createTextButton(buttonDis * xStart, View::height * xAxisDisToBottom + buttonDis * xStart, xStart * (1.f - 2.f * buttonDis), textButtonHeight);
			resetButton.createTextButtonCustom(buttonDis * xStart, View::height * xAxisDisToBottom - buttonDis * xStart - textButtonHeight, xStart * (1.f - 2.f * buttonDis), textButtonHeight, unitButton.charSize*2);
			button.draw(buttonDis*xStart, 2.f * buttonDis * xStart, xStart * (1.f - 2.f * buttonDis), xStart / 2.f);
			mostDominantFrequencyHuman.draw((buttonDis * xStart), xStart * (4.f * buttonDis + 0.5f), xStart * (1.f - 2 * buttonDis), heightTextBox * View::height);
			mostDominantFrequency.draw((buttonDis * xStart), xStart * (6.f * buttonDis + 0.5f) + heightTextBox * View::height, xStart * (1.f - 2 * buttonDis), heightTextBox * View::height);
		}
		drawPoints(currentMode, currentViewCount, currentChannel, originalFun, transformFun, amplTransform[currentChannel], button.getValue());
		window->display();

		if (action["mousePressed"]) {
			sf::sleep(sf::milliseconds(200));
		}
		if (action["keyPressed"]) {
			sf::sleep(sf::milliseconds(50));
		}
	}
	return true;
}