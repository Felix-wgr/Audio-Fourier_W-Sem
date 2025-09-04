#include <iostream>
#include "cuda_runtime.h"
#include "device_launch_parameters.h"
#include <portaudio.h>
#include <complex>
#include <string.h>
#include "transform.hpp"
#include <numbers>
#include <bitset>
#include <crt/host_defines.h>

#define PI_F 3.14159265358979323846f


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
                resultFunction[channel][x_Value] += audioFunction[channel][sumCounter] * std::exp(-2 * PI_F * imaginary * ((float)sumCounter) * (x_Value * frequencyStep));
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
        float hann = 0.5f * (1.0f - cos(2.0f * PI_F * i / (functionLength - 1)));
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
        std::complex<float> twiddle = std::exp(-2.0f * PI_F * imaginary * (float)k / (float)size); 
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
	std::complex<float>* odd = fftHelper(funOdd, size/2);
	result = new std::complex<float>[size];
    for (int k = 0; k < size / 2; ++k) {
        std::complex<float> twiddle = std::exp(-2.0f * PI_F * imaginary * (float)k / (float)/*originalSize*/ size);
        result[k] = even[k] + twiddle * odd[k];
        result[k + size / 2] = even[k] - twiddle * odd[k];
    }
    delete[] even;
    delete[] odd;
    delete[] funEven;
    delete[] funOdd;
    return result;
}

std::complex<float>* FourierTransform::fastFourierTransformIterative(float** function, long functionLength, short channel) {
    this->sizeNum = std::ceil(log2(functionLength));
    this->lengthFFT = pow(2.f, sizeNum);
    float* filledFunction = new float[lengthFFT];
    for (int i = 0; i < functionLength; ++i) {
        float hann = 0.5f * (1.0f - cos(2.0f * PI_F *i / (functionLength - 1)));
        filledFunction[i] = function[channel][i] * hann;
    }
    std::complex<float>* result = floatToStdComplex(orderList(filledFunction, (long)(sizeNum-1.f), functionLength), lengthFFT);
    
    std::complex<float> twiddle;
    std::complex<float> imaginary(0.f, 1.f);
    std::complex<float> bufferEven;
    std::complex<float> bufferOdd;
    int blockAddOn;
    for (long i = 0; i < sizeNum - 1; ++i) {
        long packageNum = std::pow(2, sizeNum - i - 1);
        long packageLength = lengthFFT / packageNum;
        for (long j = 0; j < packageNum / 2; ++j) {
            for (long k = 0; k < packageLength / 2; ++k) {
                twiddle = std::exp(-2.f * PI_F *imaginary * static_cast<float>(k) / static_cast<float>(packageLength));
                blockAddOn = j * packageLength * 2;
                bufferEven = result[k + blockAddOn];
                bufferOdd = result[k + blockAddOn + packageLength / 2];

                result[k + blockAddOn] = bufferEven + twiddle * bufferOdd;
                result[k + blockAddOn + packageLength / 2] = bufferEven - twiddle * bufferOdd;
            }
        }
    }
    return result;
}

std::complex<float>* FourierTransform::fastFourierTransformGPU(float** function, long functionLength, short channel) {
    std::cout << "Cuda FFT started\n";
    this->sizeNum = std::ceil(log2(functionLength));
    this->lengthFFT = pow(2.f, sizeNum);
    float* filledFunction = new float[lengthFFT];
    for (int i = 0; i < functionLength; ++i) {
        float hann = 0.5f * (1.0f - cos(2.0f * PI_F *i / (lengthFFT - 1)));
        filledFunction[i] = function[channel][i] * hann;
    }
    Complex* result = floatToComplex(orderList(filledFunction, (long)(sizeNum-1), functionLength), lengthFFT);
    /*for (int i = 0; i < originalLength; ++i) {
        std::cout << "Real: " << result[i].real() << "\tImaginary: " << result[i].imag() << "\n";
    }*/
    Complex twiddle;
    Complex* devData;
    Complex imaginary(0.f, 1.f);
    Complex bufferEven;
    Complex bufferOdd;
    int blockAddOn;
    cudaMalloc(&devData, sizeof(Complex) * lengthFFT);
    cudaMemcpy(devData, result, sizeof(Complex) * lengthFFT, cudaMemcpyHostToDevice);
    for (long i = 0; i < sizeNum; ++i) {    //-1 ja nein?
        long packageNum = 1 << (sizeNum - i - 1);
        long packageLength = lengthFFT / packageNum;

        int numThreads = (packageNum / 2) * packageLength; //sollte automatisch abrunden
        int blockSize = 256;
        int numBlocks = (numThreads + blockSize - 1) / blockSize; //+ blockSize-1 damit er hoffentlich aufrundet

        fftDevice<<<numBlocks, blockSize>>> (devData, lengthFFT, sizeNum, i);
        cudaDeviceSynchronize();
    }
    cudaMemcpy(result, devData, sizeof(Complex) * lengthFFT, cudaMemcpyDeviceToHost);
    cudaFree(devData);
    std::complex<float>* returnVal = new std::complex<float>[lengthFFT];
	std::cout << "Cuda FFT ended\n";
    for (int i = 0; i < lengthFFT; ++i) {
        returnVal[i] = result[i].toStdComplex();
    }
    delete[] result;
    result = nullptr;
    return returnVal;
}

__global__ void fftDevice(Complex* result, int size, int sizeNum, int currStage) {
    int threadIndex = threadIdx.x + blockIdx.x * blockDim.x;

    long packageNum = 1 << (sizeNum - currStage - 1);
    long packageLength = size / packageNum;
    long maxIterations = (packageNum / 2) * packageLength;

    //Sicherung weil ich im letzen Block aufrunde
    if (threadIndex >= maxIterations) return;
    //j,k Loop
    long j = threadIndex / packageLength;
    long k = threadIndex % packageLength;
    //Butterflyoperations
    long blockAddOn = j * packageLength * 2;
    int evenIndex = k + blockAddOn;
    int oddIndex = evenIndex + packageLength / 2;

    Complex twiddle = Complex::twiddle(k, packageLength/2); //packageLength
    Complex bufferEven = result[evenIndex];
    Complex bufferOdd = result[oddIndex];

    result[evenIndex] = bufferEven + twiddle * bufferOdd;
    result[oddIndex] = bufferEven - twiddle * bufferOdd;
}


float* FourierTransform::orderList(float* data, long length, long functionLength) {
    float* sortedList = new float[lengthFFT];
    std::bitset<sizeof(long) * 8> currNum;
    int newPos;
    for (long i = 0; i < lengthFFT; ++i) {
        sortedList[i] = 0;
    }
    for (long i = 0; i < lengthFFT; ++i) {
        currNum = std::bitset<sizeof(long) * 8>(i);
        currNum = mirror(currNum, length);
        newPos = currNum.to_ulong();
        if (i < functionLength) {
            sortedList[newPos] = data[i];
        }
    }
    for (int i = 0; i < lengthFFT; ++i) {
        if (std::abs(sortedList[i]) > 10000.f) {
            std::cout << "FFT Length: " << lengthFFT << "\n";
            std::cout << "Function Length: " << functionLength << "\n";
            std::cout << "Pos " << i << ":\t" << sortedList[i] << "\n";
            std::cout << "Pos reverted: " << mirror(i, length).to_ulong() << "\n";
        }
    }
    return sortedList;
}

std::bitset<sizeof(long) * 8> FourierTransform::mirror(std::bitset<sizeof(long) * 8> val, int end) {
    std::bitset<1> buffer;
    for (int i = 0; i < std::floor(end / 2); ++i) {
        buffer[0] = val[i];
        val[i] = val[end - i - 1];
        val[end - i - 1] = buffer[0];
    }
    return val;
}

Complex* FourierTransform::floatToComplex(float* arr, long length) {
    Complex* result = new Complex[length];
    Complex currVal;
    currVal.imag = 0.f;
    for (long i = 0; i < length; ++i) {
        currVal.real = arr[i];
        result[i] = currVal;
    }
    return result;
}

std::complex<float>* FourierTransform::floatToStdComplex(float* arr, long length) {
    std::complex<float>* result = new std::complex<float>[length];
    std::complex<float> currVal;
    currVal._Val[1] = 0.f;
    for (long i = 0; i < length; ++i) {
        currVal._Val[0] = arr[i];
        result[i] = currVal;
    }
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
            result[row] = matrix[row]+ matrix[row+size] * std::exp(-2.f / (float)originalSize * (float)PI_F * imaginary * (float)row);
            continue;
        }
        result[row]= matrix[row-size]+ matrix[row]* std::exp(-2.f / (float)originalSize * (float)PI_F * imaginary * (float)row);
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
                twiddle[i][j] = std::exp(imaginary * 2.f * (float)PI_F/(float)n * (float)i); 
                continue;
			}
            twiddle[i][j] = 0.f;
        }
    }
    return twiddle;
}


