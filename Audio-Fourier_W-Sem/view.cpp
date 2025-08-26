#include "view.hpp"
#include "inputTextField.hpp"
#include <string>
#include <SFML/Graphics.hpp>
#include <complex>
#include <cmath>
#include <unordered_map>
#include <stdexcept>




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

}

void View::clean(){
	delete window;
}


std::array<float,2> View::findAmplitude(float** originalFun, std::complex<float>** transformFun, unsigned int functionNormLength, unsigned int functionTransLength, unsigned short channelCount) {
	float amplitudeNormal = 0;
	float amplitudeTransform = 0;
	float currentAmplitudeNormal = 0;
	float currentAmplitudeTransform = 0;

	int minLength = std::min(functionNormLength, functionTransLength);

	for (int i = 0; i < channelCount; ++i) {

		for (int j = 0; j < minLength; ++j) {
			currentAmplitudeNormal = std::abs(originalFun[i][j]);
			currentAmplitudeTransform = std::abs(transformFun[i][j]);
			if (currentAmplitudeNormal > amplitudeNormal) {
				amplitudeNormal = currentAmplitudeNormal;
			}
			if (currentAmplitudeTransform > amplitudeTransform) {
				amplitudeTransform = currentAmplitudeTransform;
			}
		}

		for (int j = minLength; j < functionNormLength; ++j) {
			currentAmplitudeNormal = std::abs(originalFun[i][j]);
			if (currentAmplitudeNormal > amplitudeNormal) {
				amplitudeNormal = currentAmplitudeNormal;
			}
		}
		for (int j = minLength; j < functionTransLength; ++j) {
			currentAmplitudeTransform = std::abs(transformFun[i][j]);
			if (currentAmplitudeTransform > amplitudeTransform) {
				amplitudeTransform = currentAmplitudeTransform;
			}
		}
	}
	std::array<float,2> returnVal = {amplitudeNormal, amplitudeTransform};
	return returnVal;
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
		std::cout << "Position: " << pos << "\tTransform Length: " << View::transformFunLength << "\tFrequenz: " << frequency << "\tFrequenzBin: " << View::frequencyBin << std::endl;
		throw std::runtime_error("Too large Frequency");
	}
	return pos;
}

void View::drawCoordinateSystem(mode currMode, int viewCount, int functionTransLength) {

	View::yMid = std::ceil(float(View::height / 2));
	View::xStart = (short)(View::width * 0.1);

	View::transformFunLength = functionTransLength;
	float factorScaleLength = 0.025f;
	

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
			xScale.setSize({ View::lineWidth , (float) window->getSize().y});
			xScale.setFillColor(sf::Color(180, 200, 255));
			xScale.setPosition({ (float)(View::xStart+ i * View::lineDis), 0.f});
			window->draw(xScale);


			xGrid.setSize({ lineWidth , (float)(factorScaleLength * window->getSize().y) });
			xGrid.setFillColor(sf::Color::Black);
			xGrid.setPosition({ (float)(View::xStart + i * View::lineDis), (float)(View::height * (View::xAxisDisToBottom - (factorScaleLength / 2))) });
			//window->draw(xGrid);
		}
		for (int i = 0; i < (int)(View::height / View::lineDis); ++i) {
			yScale.setSize({(float)window->getSize().x,lineWidth});
			yScale.setFillColor(sf::Color(180, 200, 255));
			yScale.setPosition({0.f, (float)(View::height * View::xAxisDisToBottom) - i * View::lineDis});
			window->draw(yScale);

			yGrid.setSize({ (float)(factorScaleLength * window->getSize().y), View::lineWidth});
			yGrid.setFillColor(sf::Color::Black);
			yGrid.setPosition({ (float)(View::xStart-(factorScaleLength*window->getSize().y/2)),(float)(View::height * View::xAxisDisToBottom - i * View::lineDis) });
			//window->draw(yGrid);
		}
		xAxis.setSize({(float)View::width, View::lineWidth});
		yAxis.setPosition({ (float)View::xStart, 0.f });
		xAxis.setPosition({ 0.f,(float)(View::height * View::xAxisDisToBottom)});
		xAxis.setFillColor(sf::Color::Black);
		yAxis.setFillColor(sf::Color::Black);
		
	}
	window->draw(xAxis);
	window->draw(yAxis);
}

float View::getAverage(std::complex<float>*& arr, int start, int end) {
	std::complex<float> sum(0,0); 
	for (int i = start; i < end; ++i) {
		sum += arr[i];
	}
	if (start > end) {
		std::runtime_error("Start index is greater than end index in getAverage function");
	}
	return (std::abs(sum) / (float)(end-start+1));
}

void View::drawPoints(mode currMode, int viewCount, int currChannel, float** originalFun, std::complex<float>** transformFun, float amplNormal, float amplTransform, float binWidth) {
	float ratioNorm = (float)(View::height * 0.9 / /*amplNormal*/ 1);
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
	text.setCharacterSize(10);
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
		double frequencyBefore = static_cast<double>(currDis);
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
					//std::cout << "i: " << i << "\tRestPoints: " << restPoints << "\tJ: " << j << std::endl;
					break;
				}
				int beginPoint = frequencyToPoint(static_cast<float>(frequencyBefore + betweenFrequency * j));
				int endPoint = frequencyToPoint(static_cast<float>(frequencyBefore + betweenFrequency * (j + 1)));
				currTransAmplitude = getAverage(transformFun[currChannel], beginPoint, endPoint);
				//std::cout << "Zwischenpunkte:\t" << "jetztige Amplitude: " << currTransAmplitude << "\tFrequenz: " << currentFrequency + betweenFrequency * j << "\tBeginPoint: " << beginPoint << "\tEndPoint: " << endPoint << std::endl;
				/*std::cout << "BeginPoint: " << beginPoint << std::endl;
				std::cout << "EndPoint: " << endPoint << std::endl;
				std::cout << "Amplitude 2. For Schleife zwischenNr.: " << j << "\t" << currTransAmplitude << std::endl;*/
				sf::Vector2f currPos = View::coordinateToPixel(static_cast<float>(i * static_cast<double>(View::lineDis) / static_cast<double>(pointWidth) + j), currTransAmplitude * ratioTrans, transform, viewCount);
				point.setPosition(currPos);
				point.setSize({ pointWidth, View::height * xAxisDisToBottom - currPos.y });
				point.setFillColor(sf::Color(220, 20, 60));
				window->draw(point);


			}
			if (i % 5 == 0) {
				
				sf::String frequencyText = std::to_string(currentFrequency);
				text.setString(frequencyText);
				text.setPosition(coordinateToPixel((float)i * View::lineDis / pointWidth, View::height * (View::xAxisDisToBottom-1.f) + View::height* (1.f-View::xAxisDisToBottom)/2.f, transform, viewCount));
				window->draw(text);
			}
			frequencyBefore = currentFrequency;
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

void View::illustrate(float** originalFun, std::complex<float>** transformFun, unsigned long functionNormLength, unsigned int functionTransLength, unsigned short channelCount) {
	if (!window) {
		throw std::runtime_error("Window not initialized");
	}
	window->setActive(true);
	mode currentMode = normal;
	std::array<float,2> amplitudes = findAmplitude(originalFun, transformFun, functionNormLength, functionTransLength, channelCount);
	float amplNormal = amplitudes[0];
	float amplTransform = amplitudes[1];
	unsigned int currentViewCount = 0;
	maxViewCountNorm = std::floor( (functionNormLength * pointWidth-(View::width-View::xStart)) / (View::width) );
	maxViewCountTrans= std::floor( (functionTransLength * pointWidth) / (View::width-View::xStart) );
	ViewCountRestTrans = functionTransLength- (maxViewCountTrans * (View::width-View::xStart)/2);
	std::cout << functionTransLength << std::endl;
	View::frequencyBin = View::samplingFrequency / (float)functionTransLength;
	std::cout << View::frequencyBin << std::endl;


	std::unordered_map<std::string, bool> action;
	action["isWriting"] = false;
	action["dotPressed"] = false;
	action["keyPressed"] = false;
	action["mousePressed"] = false;
	action["hasWritten"] = false;

	View::pointsPerLine = 10; // Anzahl der Punkte, die pro Linie gezeichnet werden sollen
	View::frequencyBin = View::samplingFrequency/(float)functionTransLength;

	InputTextField<float> button("Bin", View::frequencyBin*View::pointsPerLine, 2.f, *window, sf::Color(150, 150, 150));
	std::string buttonInput;
	float buttonInputNum;

	while (window->isOpen()) {
		action["hasWritten"] = false;
		while (const std::optional event = window->pollEvent()) {
			if (event->is<sf::Event::Closed>()) {
				window->close();
			}
			else if (event->is<sf::Event::Resized>()) {
				sf::View view(sf::FloatRect({ 0.f, 0.f }, sf::Vector2f(window->getSize()))); //1. Parameter gibt Position an
				sf::Vector2u newSize = window->getSize();
				width = newSize.x;
				height = newSize.y;
				window->setView(view);
			}
			if (action["isWriting"]) {
				if (const auto* textEntered = event->getIf<sf::Event::TextEntered>()){
					if (textEntered->unicode < 128) {
						//std::cout << "Char typed: " << static_cast<char>(textEntered->unicode) << std::endl;
						if (textEntered->unicode ==  '\n') {
							action["isWriting"] = false;
						}
						if(textEntered->unicode == '\b') {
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
			}
		}

		if (currentMode == transform) {
			if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
				sf::Vector2i mousePos = sf::Mouse::getPosition(*window);
				sf::RectangleShape up = button.getUpZone();
				sf::RectangleShape down = button.getDownZone();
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
			button.setMaxValue(View::samplingFrequency/((View::width-View::xStart)/View::pointWidth));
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

		//Zeichnen

		window->clear(sf::Color::White);
		drawCoordinateSystem(currentMode, currentViewCount, functionTransLength);
		if (currentMode == transform) {
			button.draw(0.f, 0.f, View::xStart, View::xStart / 2.f);
		}
		drawPoints(currentMode, currentViewCount, 0, originalFun, transformFun, amplNormal, amplTransform, button.getValue());
		window->display();

		if (action["mousePressed"]) {
			sf::sleep(sf::milliseconds(200));
		}
		if (action["keyPressed"]) {
			sf::sleep(sf::milliseconds(50));
		}
		
		action["mousePressed"] = false;
		action["keyPressed"] = false;
	}
}
