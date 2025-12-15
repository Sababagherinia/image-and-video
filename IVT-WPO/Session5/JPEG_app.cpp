// Compilation: g++ -Wall -Wextra -pedantic -o JPEG_app JPEG_app.cpp

# include <iostream>
# include <cmath>
# include <fstream>
using namespace std;


// definig the quality matrix globally
static const int Q50[8][8] = {
    {16,11,10,16,24,40,51,61},
    {12,12,14,19,26,58,60,55},
    {14,13,16,24,40,57,69,56},
    {14,17,22,29,51,87,80,62},
    {18,22,37,56,68,109,103,77},
    {24,35,55,64,81,104,113,92},
    {49,64,78,87,103,121,120,101},
    {72,92,95,98,112,100,103,99}
};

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

// transform function that produce DCT coefficients from a 2D signal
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

    // Write contiguous block of floats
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

void jpegapprox(
    const float* input,
    float* output,
    int width,
    int height
) {
    // static const int Q50[8][8] = {
    //     {16,11,10,16,24,40,51,61},
    //     {12,12,14,19,26,58,60,55},
    //     {14,13,16,24,40,57,69,56},
    //     {14,17,22,29,51,87,80,62},
    //     {18,22,37,56,68,109,103,77},
    //     {24,35,55,64,81,104,113,92},
    //     {49,64,78,87,103,121,120,101},
    //     {72,92,95,98,112,100,103,99}
    // };

    float block[64];
    float* dct_block;
    float* idct_block;

    for (int by = 0; by < height; by += 8) {
        for (int bx = 0; bx < width; bx += 8) {

            // ---- Extract 8x8 block ----
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++)
                    block[y * 8 + x] = input[(by + y) * width + (bx + x)];

            // ---- DCT ----
            dct_block = dct2d(block, 8, 8);

            // ---- Quantization ----
            for (int y = 0; y < 8; y++) {
                for (int x = 0; x < 8; x++) {
                    int q = Q50[y][x];
                    dct_block[y * 8 + x] = roundf(dct_block[y * 8 + x] / q);
                }
            }

            // ---- Inverse Quantization ----
            for (int y = 0; y < 8; y++) {
                for (int x = 0; x < 8; x++) {
                    int q = Q50[y][x];
                    dct_block[y * 8 + x] *= q;
                }
            }

            // ---- IDCT ----
            idct_block = idct2d(dct_block, 8, 8);

            // ---- Store reconstructed block ----
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++)
                    output[(by + y) * width + (bx + x)] = idct_block[y * 8 + x];

            delete[] dct_block;
            delete[] idct_block;
        }
    }
}

void encodeDCT(
    const float* input, 
    float* qcoeffs,        // output: quantized DCT blocks
    int width, 
    int height
) {
    float block[64];

    for (int by = 0; by < height; by += 8) {
        for (int bx = 0; bx < width; bx += 8) {

            // ---- Extract 8x8 block ----
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++)
                    block[y * 8 + x] = input[(by + y) * width + (bx + x)];

            // ---- DCT ----
            float* dct_block = dct2d(block, 8, 8);

            // ---- Quantization ----
            for (int y = 0; y < 8; y++) {
                for (int x = 0; x < 8; x++) {
                    float c = dct_block[y * 8 + x];
                    qcoeffs[(by + y) * width + (bx + x)] = 
                        roundf(c / Q50[y][x]);
                }
            }

            delete[] dct_block;
        }
    }
}

void decodeDCT(
    const float* qcoeffs, 
    float* output,         // reconstructed image
    int width, 
    int height
) {
    float block[64];

    for (int by = 0; by < height; by += 8) {
        for (int bx = 0; bx < width; bx += 8) {

            // ---- Inverse Quantization ----
            for (int y = 0; y < 8; y++) {
                for (int x = 0; x < 8; x++) {
                    float q = qcoeffs[(by + y) * width + (bx + x)];
                    block[y * 8 + x] = q * Q50[y][x];
                }
            }

            // ---- IDCT ----
            float* idct_block = idct2d(block, 8, 8);

            // ---- Store result ----
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++)
                    output[(by + y) * width + (bx + x)] = 
                        idct_block[y * 8 + x];

            delete[] idct_block;
        }
    }
}

// clip the image between 0, 255
void clip(const float* recon, float* output, int width, int height){
   for (int j = 0; j < width; j++) {
    for (int i = 0; i < height; i++) {
        if (recon[i*width + j] < 0.0f){ 
            output[i*width + j] = 0.0f;
        }
        else if (recon[i*width + j] > 255.0f){
            output[i*width + j] = 255.0f;
        }
        else{
            output[i*width + j] = recon[i*width + j];

        }
    }
}
}

// round the values
void round(const float* recon, float* output, int width, int height){
   for (int j = 0; j < width; j++) {
    for (int i = 0; i < height; i++) {
            output[i*width + j] = roundf(recon[i*width + j]);
    }
}
}

void buildDCImage32(
    const float* qcoeffs,   // quantized DCT coefficients from encodeDCT()
    float* dcImage,         // output 32×32 image
    int width,
    int height
) {
    for (int by = 0; by < height; by += 8) {
        for (int bx = 0; bx < width; bx += 8) {


            float DC = qcoeffs[by * width + bx];  
            // index (0,0) of the block

            dcImage[(by/8) * (width/8) + (bx/8)] = DC;
            }
    }
}

// create a text file containing successive differences between quantized DC terms of each block
void createDCDiffFile(
    const float* DCqcoeffs,   // quantized DCT coefficients from encodeDCT()
    const char* filename,   // output text file name
    int width,
    int height
) {
    ofstream file(filename);
    if (!file) {
        cerr << "Error opening file '" << filename << "' for writing." << endl;
        return;
    }

    float prevDC = 0.0f;

    for (int y = 0; y < height; y += 1) {
        for (int x = 0; x < width; x += 1) {

            float DC = DCqcoeffs[y * width + x];  
            // index (0,0) of the block

            float diff = DC - prevDC;
            file << diff << endl;

            prevDC = DC;
        }
    }

    file.close();
}

// reconstruct image from DC diff file
void readDCDiffFile(
    const char* filename,   // input text file name
    float* dcImage,         // output 32×32 image
    int width,
    int height
) {
    ifstream file(filename);
    if (!file) {
        cerr << "Error opening file '" << filename << "' for reading." << endl;
        return;
    }

    float prevDC = 0.0f;

    for (int y = 0; y < height; y += 1) {
        for (int x = 0; x < width; x += 1) {

            float diff;
            file >> diff;

            float DC = prevDC + diff;

            dcImage[y * width + x] = DC;

            prevDC = DC;
        }
    }

    file.close();
}

void buildDCCoeff256(
    const float* dc32,   // 32×32 DC terms
    float* coeff256,     // 256×256 full coefficient buffer
    int width,           // = 256
    int height           // = 256
) {
    for (int by = 0; by < height; by += 8) {
        for (int bx = 0; bx < width; bx += 8) {

            float DC = dc32[(by/8) * (width/8) + (bx/8)];

            // Fill coefficients:
            // (0,0) = DC
            // (others) = 0
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++)
                    coeff256[(by + y) * width + (bx + x)] = 
                        (y == 0 && x == 0 ? DC : 0.0f);
        }
    }
}

int main() {
    // Quantization Matrix for Quality Factor 50
// int Q50[8][8] = {
//     {16, 11, 10, 16, 24, 40, 51, 61},
//     {12, 12, 14, 19, 26, 58, 60, 55},
//     {14, 13, 16, 24, 40, 57, 69, 56},
//     {14, 17, 22, 29, 51, 87, 80, 62},
//     {18, 22, 37, 56, 68,109,103, 77},
//     {24, 35, 55, 64, 81,104,113, 92},
//     {49, 64, 78, 87,103,121,120,101},
//     {72, 92, 95, 98,112,100,103, 99}
// };

// store("Quantization_Matrix_Q50.bin", Q50[0][0], 8, 8);

// // approximate an image using JPEG-like approach
    const int width = 256;
    const int height = 256;
    float* input_image = new float[width * height];
    float* output_image = new float[width * height];
    float* qcoeffs = new float[width * height];
    float* dcImage = new float[32 * 32];
    float* dc256 = new float[width * height];
    float* dcImagerec = new float[32 * 32];

    // Load input image
    if (!load("D:/uni_vub/image and video/IVT-WPO/Session3/parrot_256x256.raw", input_image, width, height)) {
        cerr << "Failed to load input image." << endl;
        delete[] input_image;
        delete[] output_image;
        return -1;
    }

    // // Perform JPEG-like approximation
    // jpegapprox(input_image, output_image, width, height);

    encodeDCT(input_image, qcoeffs, width, height);

    // store("quantization_quefficients.bin", qcoeffs, width, height);
    buildDCImage32(qcoeffs, dcImage, width, height);
    // createDCDiffFile(dcImage, "DCDiffs.txt", 32, 32);
    readDCDiffFile("DCDiffs.txt", dcImagerec, 32, 32);

    // for (int i = 0; i < 32; ++i) {
    //     for (int j = 0; j < 32; ++j) {
    //         cout << dcImagerec[i*32 + j] << " ";
    //     }
    //     cout << endl;
    // }

    buildDCCoeff256(dcImagerec, dc256, width, height);

    // for (int i = 0; i < 32; ++i) {
    //     for (int j = 0; j < 32; ++j) {
    //         cout << dcImagerec[i*32 + j] << " ";
    //     }
    //     cout << endl;
    // }

    decodeDCT(dc256, output_image, width, height);

    // clip(output_image, output_image, width, height);
    // round(output_image, output_image, width, height);

    // encodeDCT(input_image, qcoeffs, 32, 32);    

    // Store output image
    if (store("DCimage3.bin", output_image, width, height) != 0) {
        cerr << "Failed to store output image." << endl;
        delete[] input_image;
        delete[] output_image;
        return -1;
    }

    delete[] input_image;
    delete[] output_image;
    delete[] qcoeffs;
    delete[] dcImage;
    delete[] dc256;
    delete[] dcImagerec;

return 0;
}