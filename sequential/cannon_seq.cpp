#include "matrix_helpers.h"
#include <chrono>

int main(int argc, char* argv[])
{

int n = 3;
if (argc > 1)
{
    n = stoi(argv[1]);
}
vector<double> A,B; // Input Vectors
vector<double> C(n*n,0.0); // Output vector -- Initialized with 0

fillMatrix(A,n,17); // Input, Size, Seed
fillMatrix(B,n,100);

auto start = chrono::high_resolution_clock::now(); // Starting Time

for (int i = 0; i < n; i++)
{
    for (int k = 0; k < n; k++)
    {
        for (int j = 0; j < n; j++)
        {
            C[i * n + j] += A[i * n + k] * B[k * n + j];
        }
    }
}

auto end = chrono::high_resolution_clock::now(); // Ending Time
double elapsed = chrono::duration<double>(end - start).count();

if (n <= 10)
{
    printMatrix(A, n, "A");
    printMatrix(B, n, "B");
    printMatrix(C, n, "C"); 
}

cout << "Sequential Time (n=" << n << "): " << elapsed << " s\n";
saveForVisualizer("Sequential", n, A, B, C, elapsed, 1);
return 0;
}