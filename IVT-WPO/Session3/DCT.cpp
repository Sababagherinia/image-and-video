// DCT.cpp
// Compilation: g++ -std=c++17 DCT.cpp -o DCT.exe
# include <iostream>
# include <cmath>
# include <fstream>
using namespace std;


// visualization of the orthogonal matrix
int store(const char *filename, const float *image, const int width, const int height) {
    if (!filename || !image || width <= 0 || height <= 0) {
        std::cerr << "store: invalid arguments" << std::endl;
        return -1;
    }

    ofstream file(filename, ios::out | ios::binary);
    if (!file) {
        std::cerr << "Error opening file '" << filename << "' for writing." << std::endl;
        return -1;
    }

    // Write contiguous block of floats (native float is 32-bit on most platforms)
    const std::size_t count = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    file.write(reinterpret_cast<const char*>(image), count * sizeof(float));
    file.close();
    return 0;
}

int load(const char *filename, float *image, const int width, const int height) {
    if (!filename || !image || width <= 0 || height <= 0) {
        std::cerr << "load: invalid arguments" << std::endl;
        return 0;
    }

    ifstream file(filename, ios::in | ios::binary);
    if (!file) {
        std::cerr << "Error opening file '" << filename << "' for reading." << std::endl;
        return 0;
    }

    // Read contiguous block of floats (native float is 32-bit on most platforms)
    const std::size_t count = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    file.read(reinterpret_cast<char*>(image), count * sizeof(float));
    file.close();
    return 1;
}

// transform function that produce DCT coefficients from a 1D signal
float* dct1d(const float* signal, int N) {
    float* coeff = new float[N];
    float PI = 3.141592f;
    for (int k = 0; k < N; k++) {
        double sum = 0.0;

        for (int n = 0; n < N; n++) {
            sum += signal[n] * cos(PI * (n + 0.5) * k / N);
        }
        // Normalization factor compute the Euclidean length of all basis vectors
        float alpha = (k == 0) ? sqrt(1.0f / N) : sqrt(2.0f / N);
        coeff[k] = alpha * sum;
    }

    return coeff;
}

int main() {
    const int N = 256;
    // Create the orthogonal matrix
    float (*A)[256] = new float[N][256];
    load("grayImage.raw", &A[0][0], N, N);

    // getting only first row
    float* first_row = A[0];
    float* DCT_coeff = dct1d(first_row, N);

    // store the DCT coefficients
    store("Gray_1D_coefficients.bin", DCT_coeff, N, 1);
    
    delete[] DCT_coeff;
    delete[] A;
    
    return 0;
}