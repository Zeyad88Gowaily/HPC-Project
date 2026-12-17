#pragma once
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

// Fill an n x n matrix (1D row-major) with deterministic numbers 1..9
inline void fillMatrix(vector<double>& mat, int n, unsigned int seed) {
    mat.resize(n * n);
    srand(seed);
    for (int i = 0; i < n * n; i++) {
        mat[i] = (rand() % 9) + 1;
    }
}

// Print an n x n matrix (use for small n <= 10)
inline void printMatrix(const vector<double>& mat, int n, string name) {
    cout << name << " (" << n << "x" << n << "):\n";
    for (int r = 0; r < n; r++) {
        for (int c = 0; c < n; c++) {
            cout << mat[r * n + c] << "\t";
        }
        cout << "\n";
    }
    cout << "\n";
}

// Smallest multiple of q that is >= n
inline int computePaddedSize(int n, int q) {
    return ((n + q - 1) / q) * q;
}

// Copy n x n matrix into top-left of a zero-filled n_pad x n_pad matrix
inline vector<double> padMatrix(const vector<double>& src, int n, int n_pad) {
    vector<double> dst(n_pad * n_pad, 0.0);
    for (int r = 0; r < n; r++) {
        for (int c = 0; c < n; c++) {
            dst[r * n_pad + c] = src[r * n + c];
        }
    }
    return dst;
}

// Extract top-left n x n matrix back from n_pad x n_pad matrix
inline vector<double> unpadMatrix(const vector<double>& src, int n_pad, int n) {
    vector<double> dst(n * n, 0.0);
    for (int r = 0; r < n; r++) {
        for (int c = 0; c < n; c++) {
            dst[r * n + c] = src[r * n_pad + c];
        }
    }
    return dst;
}

// Check if two n x n matrices match within a small tolerance
inline bool verifyMatrices(const vector<double>& C1, const vector<double>& C2, int n) {
    for (int i = 0; i < n * n; i++) {
        if (fabs(C1[i] - C2[i]) > 1e-6) {
            return false;
        }
    }
    return true;
}

// Export small runs (n <= 4) to report/live_data.js for the live HTML visualizer
inline void saveForVisualizer(string mode, int n,
                              const vector<double>& A,
                              const vector<double>& B,
                              const vector<double>& C,
                              double elapsed, int workers = 1) {
    if (n < 2 || n > 4) return;
    ofstream out("report/live_data.js");
    if (!out) return;

    auto writeArr = [&](const vector<double>& v) {
        out << "[";
        for (int i = 0; i < n * n; i++) {
            out << v[i] << (i + 1 < n * n ? "," : "");
        }
        out << "]";
    };

    out << "window.LIVE_RUN = {"
        << "ts:" << time(nullptr) << ","
        << "mode:\"" << mode << "\","
        << "n:" << n << ","
        << "workers:" << workers << ","
        << "time:" << elapsed << ","
        << "A:"; writeArr(A); out << ","
        << "B:"; writeArr(B); out << ","
        << "C:"; writeArr(C);
    out << "};\n";
}
