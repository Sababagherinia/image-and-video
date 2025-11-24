// DCT.cpp
// Compilation: g++ -Wall -Wextra -pedantic -o DCT DCT.cpp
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

float* thresholdDCT(float* coeffs, int N, int T) {
    float* coeff_zero = new float[N];
    for (int i = 0; i < N; ++i) {
        if (std::abs(coeffs[i]) < T) {
            coeff_zero[i] = 0.0f;
        }
        else{
            coeff_zero[i] = coeffs[i];
        }
    }
    return coeff_zero;
}

int countNonZero(const float* coeffs, int N) {
    int count = 0;
    for (int i = 0; i < N; ++i) {
        if (coeffs[i] != 0.0f) count++;
    }
    return count;
}

// Inverse DCT: reconstruct signal from DCT coefficients using transposed matrix
float* idct1d(const float* coeffs, int N) {
    float* signal = new float[N];
    float PI = 3.141592f;
    
    for (int n = 0; n < N; n++) {
        double sum = 0.0;
        
        for (int k = 0; k < N; k++) {
            // Normalization factor (transpose means same alpha values)
            float alpha = (k == 0) ? sqrt(1.0f / N) : sqrt(2.0f / N);
            sum += alpha * coeffs[k] * cos(PI * (n + 0.5) * k / N);
        }
        
        signal[n] = sum;
    }
    
    return signal;
}

float MSE(const float *imageA, const float *imageB, const int width, const int height){
    if(!imageA || !imageB || width <= 0 || height <= 0) {
        std::cerr << "MSE: invalid arguments" << std::endl;
        return -1.0f;
    }

    const std::size_t count = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    float mse = 0.0f;
    for (std::size_t i = 0; i < count; ++i) {
        float diff = imageA[i] - imageB[i];
        mse += diff * diff;
    }
    mse /= static_cast<float>(count);
    return mse;
}

float PSNR(const float *imageA, const float *imageB, const int width, const int height, const float max_pixel=255.0f){
    float mse = MSE(imageA, imageB, width, height);
    if(mse < 0.0f) {
        return -1.0f; // error in MSE computation
    }
    if(mse == 0.0f) {
        return INFINITY; // images are identical
    }
    float psnr = 20.0f * log10(max_pixel / sqrt(mse));
    return psnr;
}

int main() {
    const int N = 256;
    // Create the orthogonal matrix
    float (*A)[256] = new float[N][256];
    load("parrot_256x256.raw", &A[0][0], N, N);

    // getting only first row
    float* first_row = A[0];
    float* DCT_coeff = dct1d(first_row, N);

    // store the DCT coefficients
    // store("DCT_1D_coefficients.bin", DCT_coeff, N, 1);

    // int count1 = countNonZero(DCT_coeff, N);
    // cout << count1 << endl;

//     for (int i = 0; i < N; ++i) {
//     cout << (DCT_coeff[i] == 0 ? "0":"x");
// }
//     cout << endl;
    float* zero_1 = thresholdDCT(DCT_coeff, N, 1);
    float* zero_10 = thresholdDCT(DCT_coeff, N, 10);
    float* zero_20 = thresholdDCT(DCT_coeff, N, 20);
    float* zero_30 = thresholdDCT(DCT_coeff, N, 30);

    // int count2 = countNonZero(DCT_coeff, 256);

    // cout << count2 << endl;


//     for (int i = 0; i < N; ++i) {
//     cout << (DCT_coeff[i] == 0 ? "0":"x");
// }
//     cout << endl;
    
    // Reconstruct signal using IDCT (inverse transform with transposed matrix)
    float* reconstructed_1 = idct1d(zero_1, N);
    float* reconstructed_10 = idct1d(zero_10, N);
    float* reconstructed_20 = idct1d(zero_20, N);
    float* reconstructed_30 = idct1d(zero_30, N);
    
    float mse_1 = MSE(first_row, reconstructed_1, 256, 1);
    float mse_10 = MSE(first_row, reconstructed_10, 256, 1);
    float mse_20 = MSE(first_row, reconstructed_20, 256, 1);
    float mse_30 = MSE(first_row, reconstructed_30, 256, 1);

    cout << "MSE for thresh 1:" << mse_1 << endl;
    cout << "MSE for thresh 10:" << mse_10 << endl;
    cout << "MSE for thresh 20:" << mse_20 << endl;
    cout << "MSE for thresh 30:" << mse_30 << endl;

    float psnr_1 = PSNR(first_row, reconstructed_1, 256, 1);
    float psnr_10 = PSNR(first_row, reconstructed_10, 256, 1);
    float psnr_20 = PSNR(first_row, reconstructed_20, 256, 1);
    float psnr_30 = PSNR(first_row, reconstructed_30, 256, 1);

    cout << "PSNR for thresh 1:" << psnr_1 << endl;
    cout << "PSNR for thresh 10:" << psnr_10 << endl;
    cout << "PSNR for thresh 20:" << psnr_20 << endl;
    cout << "PSNR for thresh 30:" << psnr_30 << endl;
    
    delete[] DCT_coeff;
    delete[] zero_1;
    delete[] zero_10;
    delete[] zero_20;
    delete[] zero_30;
    delete[] reconstructed_1;
    delete[] reconstructed_10;
    delete[] reconstructed_20;
    delete[] reconstructed_30;
    delete[] A;
    
    return 0;
}