#pragma once
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

// Fill an n x n matrix with random integers from 1 to 9
inline void fillMatrix(vector<double>& matrix, int matrixSize, unsigned int seed)
{
    int totalElements = matrixSize * matrixSize;
    matrix.resize(totalElements);
    srand(seed);

    for (int index = 0; index < totalElements; index++)
    {
        matrix[index] = (rand() % 9) + 1;
    }
}

// Print an n x n matrix
inline void printMatrix(const vector<double>& matrix, int matrixSize, string matrixName)
{
    cout << matrixName << " (" << matrixSize << "x" << matrixSize << "):\n";

    for (int row = 0; row < matrixSize; row++)
    {
        for (int column = 0; column < matrixSize; column++)
        {
            cout << matrix[row * matrixSize + column] << "\t";
        }
        cout << "\n";
    }
    cout << "\n";
}

// Round matrixSize up to the next multiple of gridSize
inline int computePaddedSize(int matrixSize, int gridSize)
{
    int remainder = matrixSize % gridSize;
    if (remainder == 0)
    {
        return matrixSize;
    }
    return matrixSize + (gridSize - remainder);
}

// Copy matrix into a larger zero-filled matrix
inline vector<double> padMatrix(const vector<double>& source, int originalSize, int paddedSize)
{
    vector<double> padded(paddedSize * paddedSize, 0.0);

    for (int row = 0; row < originalSize; row++)
    {
        for (int column = 0; column < originalSize; column++)
        {
            padded[row * paddedSize + column] = source[row * originalSize + column];
        }
    }
    return padded;
}

// Remove extra zero rows and columns
inline vector<double> unpadMatrix(const vector<double>& padded, int paddedSize, int originalSize)
{
    vector<double> result(originalSize * originalSize, 0.0);

    for (int row = 0; row < originalSize; row++)
    {
        for (int column = 0; column < originalSize; column++)
        {
            result[row * originalSize + column] = padded[row * paddedSize + column];
        }
    }
    return result;
}

// Compare two matrices element by element
inline bool verifyMatrices(const vector<double>& firstMatrix, const vector<double>& secondMatrix, int matrixSize)
{
    int totalElements = matrixSize * matrixSize;

    for (int index = 0; index < totalElements; index++)
    {
        double difference = fabs(firstMatrix[index] - secondMatrix[index]);
        if (difference > 1e-6)
        {
            return false;
        }
    }
    return true;
}

// Simple sequential multiplication used to check parallel output
inline vector<double> multiplySimple(const vector<double>& matrixA, const vector<double>& matrixB, int matrixSize)
{
    vector<double> result(matrixSize * matrixSize, 0.0);

    for (int row = 0; row < matrixSize; row++)
    {
        for (int middle = 0; middle < matrixSize; middle++)
        {
            for (int column = 0; column < matrixSize; column++)
            {
                result[row * matrixSize + column] +=
                    matrixA[row * matrixSize + middle] * matrixB[middle * matrixSize + column];
            }
        }
    }
    return result;
}

// Export small runs (2x2 to 4x4) for the HTML visualizer
inline void saveForVisualizer(string mode, int matrixSize,
                              const vector<double>& matrixA,
                              const vector<double>& matrixB,
                              const vector<double>& matrixC,
                              double elapsedTime, int workerCount = 1)
{
    if (matrixSize < 2 || matrixSize > 4)
    {
        return;
    }

    ofstream outputFile("report/live_data.js");
    if (!outputFile)
    {
        return;
    }

    int totalElements = matrixSize * matrixSize;

    outputFile << "window.LIVE_RUN = {"
               << "ts:" << time(nullptr) << ","
               << "mode:\"" << mode << "\","
               << "n:" << matrixSize << ","
               << "workers:" << workerCount << ","
               << "time:" << elapsedTime << ",A:[";

    for (int index = 0; index < totalElements; index++)
    {
        outputFile << matrixA[index];
        if (index + 1 < totalElements) outputFile << ",";
    }

    outputFile << "],B:[";
    for (int index = 0; index < totalElements; index++)
    {
        outputFile << matrixB[index];
        if (index + 1 < totalElements) outputFile << ",";
    }

    outputFile << "],C:[";
    for (int index = 0; index < totalElements; index++)
    {
        outputFile << matrixC[index];
        if (index + 1 < totalElements) outputFile << ",";
    }

    outputFile << "]};\n";
}
