#include "matrix_helpers.h"
#include <omp.h>

int main(int argc,char* argv[])
{

    int n = 3;
    int nthreads = 4;
    if (argc > 1)
    {
        n = stoi(argv[1]);
    }
    if(argc > 2)
    {
        nthreads = stoi(argv[2]);
    }
    
    omp_set_num_threads(nthreads);

    int q = max(1, (int)sqrt(nthreads));
    int nPad = computePaddedSize(n,q);
    int b = nPad / q;



}