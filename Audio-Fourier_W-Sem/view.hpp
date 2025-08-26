#pragma once
#include <complex>
#include <SFML/Graphics.hpp>
#include "port.hpp"
#include "inputTextField.hpp"
#include <vector>



enum mode { normal, transform };
class View {
//private:
private:
	static View instance;
	static sf::RenderWindow* window;
	static unsigned short height;
	static unsigned short width;
	static unsigned short samplingFrequency;
	static unsigned short yMid;
	static unsigned short xStart;
	static unsigned int maxViewCountNorm;
	static unsigned int maxViewCountTrans;
	static unsigned int ViewCountRestTrans;
	static unsigned int transformFunLength;
	static unsigned int pointsPerLine;
	static float lineWidth;
	static float lineDis;
	static float xAxisDisToBottom;
	static float pointWidth;
	static float frequencyBin; 

	static unsigned int frequencyToPoint(float frequency);
	static std::array<float, 2> findAmplitude(float** originalFun, std::complex<float>** transformFun, unsigned int functionNormLength, unsigned int functionTransLength, unsigned short channelCount);
	static sf::Vector2f coordinateToPixel(float x, float y, mode currMode, int viewCount);
	static float getAverage(std::complex<float>*& data, int begin, int end);

public:
	View(const View&) = delete;
	View();
	~View();

	static View& Get();
	static void init(sf::RenderWindow& window, unsigned short samplingFrequency);
	static void clean();

	static sf::RenderWindow& createWindow();
	static sf::RenderWindow& getWindow(){return *window;}
	static void drawCoordinateSystem(mode currMode, int viewCount, int functionTransLength);
	static void drawPoints(mode currMode, int viewCount, int currChannel, float** originalFun, std::complex<float>** transformFun, float amplNormal, float amplTransform, float binWidth);
	static void illustrate(float** originalFun, std::complex<float>** transformFun, unsigned long functionNormLength, 
							unsigned int functionTransLength, unsigned short channelCount);

};