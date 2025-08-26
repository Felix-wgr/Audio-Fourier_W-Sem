#pragma once
#include <iostream>
#include <portaudio.h>
#include <complex>
#include <string.h>
#include <math.h>


class FourierTransform {
public:
    FourierTransform(float frequencyStep, float endFrequency);
    FourierTransform();
    ~FourierTransform();
    std::complex<float>** discreteFourierTransform(float** function, long functionLength, short inChannelCount);
    std::complex<float>* fastFourierTransform(float** function, long functionLength, short channel);
    float getFrequencyStep() const;
    void setFrequencyStep(float step);
    float getEndFrequency() const;
    void setEndFrequency(float freq);
    int getLengthFFT();

private:
    float frequencyStep;
    float endFrequency;
    int lengthFFT;
	std::complex<float>* fftHelper(float* function, int size);
	std::complex<float>** matrixMultiplication(std::complex<float>** matrix1, std::complex<float>** matrix2, int rows1, int cols1, int cols2);
    std::complex<float>** twiddleMatrix(int size, int n);
	std::complex<float>* twiddleMatrixMultiplication(std::complex<float>* matrix, int size, int originalSize);
    
};