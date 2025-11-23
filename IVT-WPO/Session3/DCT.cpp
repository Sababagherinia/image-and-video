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

// transpose function to compute the DCT coefficients
float (*transpose(float (*matrix)[256], const int N))[256]{
    float PI = 3.141592f;
        for (int i=0; i<256; i++) {
        for (int j=0; j<256; j++) {
            matrix[i][j] += 0.5 + 0.5*cos(j*PI/256)*cos(i*PI/256);
        }
    }
    return matrix;
}

int main() {
    const int N = 256;
    // Create the orthogonal matrix
    float (*A)[256] = new float[N][256];
    load("parrot_256x256.raw", A, N, N);

    float (*A_transposed)[256] = transpose(A, N);
    // only first row
    float (*I)[256] = new float[0][256];
    I = A_transposed[0][256];

    store("DCT_transposed-parrot.bin", I, N, N);
    
    return 0;
}