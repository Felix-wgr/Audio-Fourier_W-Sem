#pragma once
#include <iostream>
#include <portaudio.h>
#include <complex>
#include <string.h>
#include <math.h>
#include <bitset>
#include <crt/host_defines.h>

#define PI_F 3.14159265358979323846f


struct Complex {
    float real;
    float imag;

    __host__ __device__ Complex() : real(0.f), imag(0.f) {}

    __host__ __device__ Complex(float r, float i) : real(r), imag(i) {}

    __host__ __device__ Complex operator+(const Complex& other) const {
        return Complex(real + other.real, imag + other.imag);
    }

    __host__ __device__ Complex operator-(const Complex& other) const {
        return Complex(real - other.real, imag - other.imag);
    }

    __host__ __device__ Complex operator*(const Complex& other) const {
        return Complex(real * other.real - imag * other.imag, real * other.imag + imag * other.real);
    }

    __host__ __device__ Complex& operator=(const Complex& other) {
        this->real = other.real;
        this->imag = other.imag;
        return *this;
    }

    __host__ __device__ static Complex twiddle(float k, float size) {
        return Complex(cosf(-2.f * PI_F * k / size), sinf(-2.f * PI_F * k / size));
    }

    __host__ __device__ float abs() const { return sqrtf(pow(real, 2.f) + pow(imag, 2.f)); }

    std::complex<float> toStdComplex() {
        return std::complex<float>(real, imag);
    }
};

__global__ void fftDevice(Complex* result, int size, int sizeNum, int currStage);

class FourierTransform {
public:
    FourierTransform(float frequencyStep, float endFrequency);
    FourierTransform();
    ~FourierTransform();
    std::complex<float>** discreteFourierTransform(float** function, long functionLength, short inChannelCount);
    std::complex<float>* fastFourierTransform(float** function, long functionLength, short channel);
    std::complex<float>* fastFourierTransformIterative(float** function, long functionLength, short channel);
	std::complex<float>* fastFourierTransformGPU(float** function, long functionLength, short channel);
    float getFrequencyStep() const;
    void setFrequencyStep(float step);
    float getEndFrequency() const;
    void setEndFrequency(float freq);
    int getLengthFFT();

private:
    float frequencyStep;
    float endFrequency;
    int lengthFFT;
    int sizeNum;
	std::complex<float>* fftHelper(float* function, int size);
    float* orderList(float* data, long length, long functionLength);
    std::bitset<sizeof(long) * 8> mirror(std::bitset<sizeof(long) * 8> val, int end);
    std::complex<float>* floatToStdComplex(float* arr, long length);
	Complex* floatToComplex(float* arr, long length);
	std::complex<float>** matrixMultiplication(std::complex<float>** matrix1, std::complex<float>** matrix2, int rows1, int cols1, int cols2);
    std::complex<float>** twiddleMatrix(int size, int n);
	std::complex<float>* twiddleMatrixMultiplication(std::complex<float>* matrix, int size, int originalSize);
    
};