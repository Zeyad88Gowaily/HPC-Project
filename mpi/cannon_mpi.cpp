#include "matrix_helpers.h"
#include <mpi.h>

// Copy between a padded matrix and contiguous process blocks (pack or unpack)
void copyBlocks(const vector<double>& source, vector<double>& destination, int paddedSize, int gridSize, int blockSize, bool packing)
{
    int blockElements = blockSize * blockSize;
    int processCount = gridSize * gridSize;

    for (int rank = 0; rank < processCount; rank++)
    {
        int processRow = rank / gridSize;
        int processColumn = rank % gridSize;
        int bufferOffset = rank * blockElements;

        for (int localRow = 0; localRow < blockSize; localRow++)
        {
            int globalRow = processRow * blockSize + localRow;
            for (int localColumn = 0; localColumn < blockSize; localColumn++)
            {
                int globalColumn = processColumn * blockSize + localColumn;
                int matrixIndex = globalRow * paddedSize + globalColumn;
                int bufferIndex = bufferOffset + localRow * blockSize + localColumn;

                if (packing)
                    destination[bufferIndex] = source[matrixIndex];
                else
                    destination[matrixIndex] = source[bufferIndex];
            }
        }
    }
}

void multiplyBlock(const vector<double>& localA, const vector<double>& localB, vector<double>& localC, int blockSize)
{
    for (int row = 0; row < blockSize; row++)
    {
        for (int middle = 0; middle < blockSize; middle++)
        {
            double valueA = localA[row * blockSize + middle];
            for (int column = 0; column < blockSize; column++)
            {
                localC[row * blockSize + column] += valueA * localB[middle * blockSize + column];
            }
        }
    }
}

int main(int argc, char* argv[])
{
    MPI_Init(&argc, &argv);

    int processRank, processCount;
    MPI_Comm_rank(MPI_COMM_WORLD, &processRank);
    MPI_Comm_size(MPI_COMM_WORLD, &processCount);

    int gridSize = (int)round(sqrt((double)processCount));
    if (gridSize * gridSize != processCount)
    {
        if (processRank == 0)
            cout << "Error: processes must be a perfect square (1, 4, 9, 16 ...)\n";
        MPI_Finalize();
        return 1;
    }

    int matrixSize = 4;
    if (argc > 1)
    { 
        matrixSize = stoi(argv[1]);
    }
    int paddedSize = computePaddedSize(matrixSize, gridSize);
    int blockSize = paddedSize / gridSize;
    int blockElements = blockSize * blockSize;

    // 2D wraparound grid of processes
    int dimensions[2] = {gridSize, gridSize};
    int wraparound[2] = {1, 1};
    MPI_Comm gridCommunicator;
    MPI_Cart_create(MPI_COMM_WORLD, 2, dimensions, wraparound, 0, &gridCommunicator);

    int coordinates[2];
    MPI_Cart_coords(gridCommunicator, processRank, 2, coordinates);
    int processRow = coordinates[0];
    int processColumn = coordinates[1];

    vector<double> matrixA, matrixB, sendBufferA, sendBufferB;
    if (processRank == 0)
    {
        fillMatrix(matrixA, matrixSize, 17);
        fillMatrix(matrixB, matrixSize, 100);
        sendBufferA.resize(paddedSize * paddedSize);
        sendBufferB.resize(paddedSize * paddedSize);
        copyBlocks(padMatrix(matrixA, matrixSize, paddedSize), sendBufferA, paddedSize, gridSize, blockSize, true);
        copyBlocks(padMatrix(matrixB, matrixSize, paddedSize), sendBufferB, paddedSize, gridSize, blockSize, true);
    }

    vector<double> localA(blockElements), localB(blockElements), localC(blockElements, 0.0);

    MPI_Barrier(gridCommunicator);
    double startTime = MPI_Wtime();

    MPI_Scatter(sendBufferA.data(), blockElements, MPI_DOUBLE, localA.data(), blockElements, MPI_DOUBLE, 0, gridCommunicator);
    MPI_Scatter(sendBufferB.data(), blockElements, MPI_DOUBLE, localB.data(), blockElements, MPI_DOUBLE, 0, gridCommunicator);

    double cannonStartTime = MPI_Wtime();

    // Initial skew: A left by row, B up by column
    int sourceRank, destinationRank;
    MPI_Cart_shift(gridCommunicator, 1, -processRow, &sourceRank, &destinationRank);
    MPI_Sendrecv_replace(localA.data(), blockElements, MPI_DOUBLE, destinationRank, 0, sourceRank, 0, gridCommunicator, MPI_STATUS_IGNORE);

    MPI_Cart_shift(gridCommunicator, 0, -processColumn, &sourceRank, &destinationRank);
    MPI_Sendrecv_replace(localB.data(), blockElements, MPI_DOUBLE, destinationRank, 1, sourceRank, 1, gridCommunicator, MPI_STATUS_IGNORE);

    int leftSource, leftDestination, upSource, upDestination;
    MPI_Cart_shift(gridCommunicator, 1, -1, &leftSource, &leftDestination);
    MPI_Cart_shift(gridCommunicator, 0, -1, &upSource, &upDestination);

    for (int step = 0; step < gridSize; step++)
    {
        multiplyBlock(localA, localB, localC, blockSize);
        if (step < gridSize - 1)
        {
            MPI_Sendrecv_replace(localA.data(), blockElements, MPI_DOUBLE, leftDestination, 0, leftSource, 0, gridCommunicator, MPI_STATUS_IGNORE);
            MPI_Sendrecv_replace(localB.data(), blockElements, MPI_DOUBLE, upDestination, 1, upSource, 1, gridCommunicator, MPI_STATUS_IGNORE);
        }
    }

    double cannonTime = MPI_Wtime() - cannonStartTime;

    vector<double> receiveBufferC;
    if (processRank == 0) receiveBufferC.resize(paddedSize * paddedSize);
    MPI_Gather(localC.data(), blockElements, MPI_DOUBLE, receiveBufferC.data(), blockElements, MPI_DOUBLE, 0, gridCommunicator);

    MPI_Barrier(gridCommunicator);
    double elapsedTime = MPI_Wtime() - startTime;

    if (processRank == 0)
    {
        vector<double> paddedC(paddedSize * paddedSize);
        copyBlocks(receiveBufferC, paddedC, paddedSize, gridSize, blockSize, false);
        vector<double> resultC = unpadMatrix(paddedC, paddedSize, matrixSize);

        if (matrixSize <= 10)
        {
            printMatrix(matrixA, matrixSize, "A");
            printMatrix(matrixB, matrixSize, "B");
            printMatrix(resultC, matrixSize, "C");
        }

        cout << "MPI Time (n=" << matrixSize << ", procs=" << processCount << "): " << elapsedTime << " s\n";
        cout << "MPI Cannon compute+shift time: " << cannonTime << " s\n";

        if (matrixSize <= 1024)
        {
            vector<double> expectedC = multiplySimple(matrixA, matrixB, matrixSize);
            if (verifyMatrices(resultC, expectedC, matrixSize))
                cout << "Verification: PASSED\n";
            else
                cout << "Verification: FAILED\n";
        }

        saveForVisualizer("MPI", matrixSize, matrixA, matrixB, resultC, elapsedTime, processCount);
    }

    MPI_Comm_free(&gridCommunicator);
    MPI_Finalize();
    return 0;
}
