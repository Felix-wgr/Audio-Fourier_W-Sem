#include <iostream>
#include <portaudio.h>
#include <complex>
#include <string.h>
#include "transform.hpp"
#include <numbers>

#define PI 3.14159265358979323846

FourierTransform::FourierTransform(float frequencyStep, float endFrequency) :frequencyStep(frequencyStep), endFrequency(endFrequency) {}
FourierTransform::FourierTransform() : frequencyStep(1), endFrequency(22000) {}
FourierTransform::~FourierTransform() {}

float FourierTransform::getFrequencyStep() const {
    return frequencyStep;
}
void FourierTransform::setFrequencyStep(float step) {
    frequencyStep = step;
}
float FourierTransform::getEndFrequency() const {
    return endFrequency;
}
void FourierTransform::setEndFrequency(float freq) {
    endFrequency = freq;
}
int FourierTransform::getLengthFFT() {
    return lengthFFT;
}

std::complex<float>** FourierTransform::discreteFourierTransform(float** audioFunction, long functionLength, short inChannelCount) {
    std::complex<float>** resultFunction = new std::complex<float>*[inChannelCount];
    for (int i = 0; i < inChannelCount; ++i) {
        resultFunction[i] = new std::complex<float>[(int)(endFrequency / frequencyStep) + 1];
    }
    //std::complex<float>* resultFunction = new std::complex<float>[(int)(endFrequency / frequencyStep) + 1];
    std::complex<float> imaginary(0.f, 1.f);
    for (int channel = 0; channel < inChannelCount; ++channel) {
        for (int x_Value = 0; x_Value * frequencyStep < endFrequency; x_Value++) {
            resultFunction[channel][x_Value] = 0;
            for (int sumCounter = 0; sumCounter < functionLength - 1; sumCounter++) {
                resultFunction[channel][x_Value] += audioFunction[channel][sumCounter] * std::exp(-2 * (float)PI * imaginary * ((float)sumCounter) * (x_Value * frequencyStep));
            }
            //resultFunction[x_Value] *= (float)(1/SAMPLE_RATE);
        }
    }
    return resultFunction;
}

std::complex<float>* FourierTransform::fastFourierTransform(float** function, long functionLength, short channel) {
    int power2 = std::ceil((std::log((float)functionLength) / std::log(2.f)));
    int size = std::pow(2, power2);     // size entspricht N
    this->lengthFFT = size;
    std::complex<float> imaginary(0.f, 1.f);
    float* filledFunction = new float[size];
    for (int i = 0; i < functionLength; ++i) {
        float hann = 0.5f * (1.0f - cos(2.0f * std::numbers::pi_v<float> * i / (functionLength - 1)));
        filledFunction[i] = function[channel][i] * hann;
        //filledFunction[i] = function[channel][i];
    }
    for (int i = functionLength; i < size; ++i) {
        filledFunction[i] = 0;
    }
    
    float* funEven = new float[std::ceil((float)size / 2.f)];
    float* funOdd = new float[std::ceil((float)size / 2.f)];

    for (int i = 0; i < size / 2; ++i) {
        funEven[i] = filledFunction[2 * i];
        funOdd[i] = filledFunction[2 * i + 1];
    }
    std::complex<float>* even = fftHelper(funEven, size / 2);
    std::complex<float>* odd = fftHelper(funOdd, size / 2);
    std::complex<float>* result= new std::complex<float>[size];
    
    for (int i = 0; i < size; ++i) {
        result[i] = std::complex<float>(0.f, 0.f);
    }

    for (int k = 0; k < size / 2; ++k) {
        std::complex<float> twiddle = std::exp(-2.0f * std::numbers::pi_v<float> * imaginary * (float)k / (float)size); 
        result[k] = even[k] + twiddle * odd[k];
        result[k + size/ 2] = even[k] - twiddle * odd[k];       //- wegen negativen Frequenzen (Symmetrie von e^-ix)
    }

    return result;
}

std::complex<float>* FourierTransform::fftHelper(float* function, int size) {
    std::complex<float>* result = nullptr;
	std::complex<float> imaginary(0.f, 1.f);
    if (size <= 2) {
		result = new std::complex<float>[2];
		result[0] = function[0] + function[1];
        result[1] = function[0] - function[1];
		return result;
    }
    float* funEven = new float[size / 2];
    float* funOdd = new float[size / 2];
    for (int i = 0; i < size / 2; i++) {
        funEven[i] = function[2*i];
        funOdd[i] = function[2*i+1];
    }
	std::complex<float>* even = fftHelper(funEven,size/2);
	std::complex<float>* odd = fftHelper(funOdd, size / 2);
	result = new std::complex<float>[size];
    for (int k = 0; k < size / 2; ++k) {
        std::complex<float> twiddle = std::exp(-2.0f * std::numbers::pi_v<float> * imaginary * (float)k / (float)/*originalSize*/ size);
        result[k] = even[k] + twiddle * odd[k];
        result[k + size / 2] = even[k] - twiddle * odd[k];
    }
    delete[] even;
    delete[] odd;
    delete[] funEven;
    delete[] funOdd;
    return result;
}


std::complex<float>** FourierTransform::matrixMultiplication(std::complex<float>** matrix1, std::complex<float>** matrix2, int rows1, int cols1, int cols2) {
    std::complex<float>** result = new std::complex<float>*[rows1];
    for (int i = 0; i < rows1; ++i) {
        result[i] = new std::complex<float>[cols2];
        for (int j = 0; j < cols2; ++j) {
            result[i][j] = 0;
            for (int k = 0; k < cols1; ++k) {
                result[i][j] += matrix1[i][k] * matrix2[k][j];
            }
        }
    }
    return result;
}

std::complex<float>* FourierTransform::twiddleMatrixMultiplication(std::complex<float>* matrix, int size, int originalSize) {
	std::complex<float>* result = new std::complex<float>[size];
	std::complex<float> imaginary(0.f, 1.f);
    for (int row = 0; row< size; ++row) {
        /*if (row == collum) {
            result[row][collum] = result[row][collum]*std::exp(imaginary * 2.f * (float)PI / (float)n * (float) row);
            continue;
        }*/
        if(row + size/2 < size) {
            result[row] = matrix[row]+ matrix[row+size] * std::exp(-2.f / (float)originalSize * (float)PI * imaginary * (float)row);
            continue;
        }
        result[row]= matrix[row-size]+ matrix[row]* std::exp(-2.f / (float)originalSize * (float)PI * imaginary * (float)row);
    }
	
    return result;
}

std::complex<float>** FourierTransform::twiddleMatrix(int size, int n) {
    std::complex<float>** twiddle = new std::complex<float>*[size];
    std::complex<float> imaginary(0.f, 1.f);
    for (int i = 0; i < size; ++i) {
        twiddle[i] = new std::complex<float>[size];
        for (int j = 0; j < size; ++j) {
            if(i == j) {
                twiddle[i][j] = std::exp(imaginary * 2.f * (float)PI/(float)n * (float)i); 
                continue;
			}
            twiddle[i][j] = 0.f;
        }
    }
    return twiddle;
}


