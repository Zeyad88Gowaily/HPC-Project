#include "matrix_helpers.h"
#include <omp.h>

int main(int argc, char* argv[])
{
    int matrixSize = 4;
    int threadCount = 4;

    if (argc > 1) 
    {
        matrixSize = stoi(argv[1]);
    }
    if (argc > 2) 
    {
        threadCount = stoi(argv[2]);
    }

    omp_set_num_threads(threadCount);

    // Split matrices into a grid of blocks and pad with zeros if needed
    int gridSize = threadCount;
    int paddedSize = computePaddedSize(matrixSize, gridSize);
    int blockSize = paddedSize / gridSize;

    vector<double> matrixA, matrixB;
    fillMatrix(matrixA, matrixSize, 17);
    fillMatrix(matrixB, matrixSize, 100);

    vector<double> paddedA = padMatrix(matrixA, matrixSize, paddedSize);
    vector<double> paddedB = padMatrix(matrixB, matrixSize, paddedSize);
    vector<double> paddedC(paddedSize * paddedSize, 0.0);

    double startTime = omp_get_wtime();

    // Each thread computes its own output blocks C(blockRow, blockColumn)
    #pragma omp parallel for collapse(2)
    for (int blockRow = 0; blockRow < gridSize; blockRow++)
    {
        for (int blockColumn = 0; blockColumn < gridSize; blockColumn++)
        {
            for (int step = 0; step < gridSize; step++)
            {
                // Cannon index combines initial skew and shift step
                int alignedBlock = (blockRow + blockColumn + step) % gridSize;

                for (int localRow = 0; localRow < blockSize; localRow++)
                {
                    int globalRow = blockRow * blockSize + localRow;

                    for (int localMiddle = 0; localMiddle < blockSize; localMiddle++)
                    {
                        int globalMiddle = alignedBlock * blockSize + localMiddle;
                        double valueA = paddedA[globalRow * paddedSize + globalMiddle];

                        for (int localColumn = 0; localColumn < blockSize; localColumn++)
                        {
                            int globalColumn = blockColumn * blockSize + localColumn;
                            double valueB = paddedB[globalMiddle * paddedSize + globalColumn];
                            paddedC[globalRow * paddedSize + globalColumn] += valueA * valueB;
                        }
                    }
                }
            }
        }
    }

    double elapsedTime = omp_get_wtime() - startTime;

    vector<double> resultC = unpadMatrix(paddedC, paddedSize, matrixSize);

    if (matrixSize <= 10)
    {
        printMatrix(matrixA, matrixSize, "A");
        printMatrix(matrixB, matrixSize, "B");
        printMatrix(resultC, matrixSize, "C");
    }

    cout << "OpenMP Time (n=" << matrixSize << ", threads=" << threadCount << "): " << elapsedTime << " s\n";

    if (matrixSize <= 1024)
    {
        vector<double> expectedC = multiplySimple(matrixA, matrixB, matrixSize);
        if (verifyMatrices(resultC, expectedC, matrixSize))
        {
            cout << "Verification: PASSED\n";
        }
        else
        {
            cout << "Verification: FAILED\n";
        }
    }

    saveForVisualizer("OpenMP", matrixSize, matrixA, matrixB, resultC, elapsedTime, threadCount);
    return 0;
}
