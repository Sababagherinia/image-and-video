// Compilation: g++ -Wall -Wextra -pedantic -o DCT_2D DCT_2D.cpp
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

float* dct2d(const float* image, int width, int height) {
    float* temp = new float[width * height];
    float* out = new float[width * height];
    
    // DCT along rows
    for (int i = 0; i < height; i++) {
        const float* row = &image[width * i];
        float* row_dct = dct1d(row, width);
        
        for (int j = 0; j < width; j++) {
            temp[i * width + j] = row_dct[j];
        }
        delete[] row_dct;  // free memory
    }
    
    // DCT along columns
    float* col = new float[height];
    for (int j = 0; j < width; j++) {
        // Extract column
        for (int i = 0; i < height; i++) {
            col[i] = temp[i * width + j];
        }
        
        float* col_dct = dct1d(col, height);
        
        // Write column back
        for (int i = 0; i < height; i++) {
            out[i * width + j] = col_dct[i];
        }
        delete[] col_dct;  // free memory
    }
    delete[] col;
    delete[] temp;
    
    return out;
}

float* thresholdDCT(float* coeffs, int N, int T) {
    float* coeff_zero = new float[N * N];  // Fixed: allocate N*N elements
    for (int j = 0; j < N; ++j){
    for (int i = 0; i < N; ++i) {
        if (std::abs(coeffs[i*N + j]) < T) {
            coeff_zero[i*N + j] = 0.0f;
        }
        else{
            coeff_zero[i*N+j] = coeffs[i*N+j];
        }
    }
}
    return coeff_zero;
}

int countNonZero(const float* coeffs, int N) {
    int count = 0;
    for (int j = 0; j < N; ++j){
    for (int i = 0; i < N; ++i) {
        if (coeffs[i * N + j] != 0.0f) count++;
    }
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

// reconstruct 2D signal from DCT coefficients
float* idct2d(const float* coeffs, int width, int height) {
    float* temp = new float[width * height];
    float* out = new float[width * height];
    
    // IDCT along columns
    float* col = new float[height];
    for (int j = 0; j < width; j++) {
        // Extract column
        for (int i = 0; i < height; i++) {
            col[i] = coeffs[i * width + j];
        }
        
        float* col_idct = idct1d(col, height);
        
        // Write column back
        for (int i = 0; i < height; i++) {
            temp[i * width + j] = col_idct[i];
        }
        delete[] col_idct;  // free memory
    }
    
    // IDCT along rows
    for (int i = 0; i < height; i++) {
        const float* row = &temp[width * i];
        float* row_idct = idct1d(row, width);
        
        for (int j = 0; j < width; j++) {
            out[i * width + j] = row_idct[j];
        }
        delete[] row_idct;  // free memory
    }
    delete[] col;
    delete[] temp;
    
    return out;
}

int main(){
    const int N = 256;
    // Create the orthogonal matrix
    float (*A)[256] = new float[N][256];
    load("D:/uni_vub/image and video/IVT-WPO/Session3/parrot_256x256.raw", &A[0][0], N, N);
    float* dct_coeff = dct2d(&A[0][0], N, N);

    // store("DCT2D_coeff.bin", dct_coeff, N, N);

    float* zero_1 = thresholdDCT(dct_coeff, N, 1);
    float* zero_10 = thresholdDCT(dct_coeff, N, 10);
    float* zero_20 = thresholdDCT(dct_coeff, N, 20);
    float* zero_30 = thresholdDCT(dct_coeff, N, 30);
    // stroring coefficients
    store("DCT2D_coeff_thresh_1.bin", zero_1, N, N);
    store("DCT2D_coeff_thresh_10.bin", zero_10, N, N);
    store("DCT2D_coeff_thresh_20.bin", zero_20, N, N);
    store("DCT2D_coeff_thresh_30.bin", zero_30, N,  N);

    cout << "counting" << endl;
    int count_1 = countNonZero(dct_coeff, N);
    int count_2 = countNonZero(zero_10, N);
    cout << "before threshold 10: " << count_1 << endl;
    cout << "after threshold 10: " << count_2 << endl;

    // reconstruct signals
    float* reconstructed = idct2d(dct_coeff, N, N);
    float* reconstructed_1 = idct2d(zero_1, N, N);
    float* reconstructed_10 = idct2d(zero_10, N, N);
    float* reconstructed_20 = idct2d(zero_20, N, N);
    float* reconstructed_30 = idct2d(zero_30, N, N);

    //  calculate MSE
    float mse = MSE(&A[0][0], reconstructed, N, N);
    float mse_1 = MSE(&A[0][0], reconstructed_1, N, N);
    float mse_10 = MSE(&A[0][0], reconstructed_10, N, N);
    float mse_20 = MSE(&A[0][0], reconstructed_20, N, N);
    float mse_30 = MSE(&A[0][0], reconstructed_30, N, N);

    cout << "MSE before threshold: " << mse << endl;
    cout << "MSE after threshold 1: " << mse_1 << endl;
    cout << "MSE after threshold 10: " << mse_10 << endl;
    cout << "MSE after threshold 20: " << mse_20 << endl;
    cout << "MSE after threshold 30: " << mse_30 << endl;

    //  calculate PSNR
    float psnr = PSNR(&A[0][0], reconstructed, N, N);
    float psnr_1 = PSNR(&A[0][0], reconstructed_1, N, N);
    float psnr_10 = PSNR(&A[0][0], reconstructed_10, N, N);
    float psnr_20 = PSNR(&A[0][0], reconstructed_20, N, N);
    float psnr_30 = PSNR(&A[0][0], reconstructed_30, N, N);

    cout << "PSNR before threshold: " << psnr << endl;
    cout << "PSNR after threshold 1: " << psnr_1 << endl;
    cout << "PSNR after threshold 10: " << psnr_10 << endl;
    cout << "PSNR after threshold 20: " << psnr_20 << endl;
    cout << "PSNR after threshold 30: " << psnr_30 << endl;

    // store reconstructed images
    store("reconstructed_DCT_2D.bin", reconstructed, N, N);
    store("reconstructed_DCT_2D_thresh_1.bin", reconstructed_1, N, N);
    store("reconstructed_DCT_2D_thresh_10.bin", reconstructed_10, N, N);
    store("reconstructed_DCT_2D_thresh_20.bin", reconstructed_20, N, N);
    store("reconstructed_DCT_2D_thresh_30.bin", reconstructed_30, N, N);



    delete[] dct_coeff;
    delete[] zero_10;
    delete[] zero_1;
    delete[] zero_20;
    delete[] zero_30;
    delete[] A;
    delete[] reconstructed;
    delete[] reconstructed_10;
    delete[] reconstructed_1;
    delete[] reconstructed_20;
    delete[] reconstructed_30;
    return 0;
}