// Compilation: g++ -Wall -Wextra -pedantic -o RLE RLE.cpp

# include <iostream>
# include <cmath>
# include <fstream>
# include <map>
#include <sstream>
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

// Zigzag order for an 8x8 block
static const int zigzag[64] = {
     0,  1,  5,  6, 14, 15, 27, 28,
     2,  4,  7, 13, 16, 26, 29, 42,
     3,  8, 12, 17, 25, 30, 41, 43,
     9, 11, 18, 24, 31, 40, 44, 53,
    10, 19, 23, 32, 39, 45, 52, 54,
    20, 22, 33, 38, 46, 51, 55, 60,
    21, 34, 37, 47, 50, 56, 59, 61,
    35, 36, 48, 49, 57, 58, 62, 63
};

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================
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

// ============================================================================
// DCT FUNCTIONS
// ============================================================================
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
        delete[] row_dct;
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
        delete[] col_dct;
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
        delete[] col_idct;
    }
    
    // IDCT along rows
    for (int i = 0; i < height; i++) {
        const float* row = &temp[width * i];
        float* row_idct = idct1d(row, width);
        
        for (int j = 0; j < width; j++) {
            out[i * width + j] = row_idct[j];
        }
        delete[] row_idct;
    }
    delete[] col;
    delete[] temp;
    
    return out;
}

// ============================================================================
// RLE ENCODING/DECODING
// ============================================================================

struct RLE {
    int run;    // number of leading zeros
    int value;  // non-zero coefficient value
};

int rle_encode_ac(
    const int block[64],
    RLE symbols[64],
    bool &eob
) {
    int count = 0;
    int run = 0;

    // AC coefficients only
    for (int i = 1; i < 64; i++) {
        int coeff = block[zigzag[i]];

        if (coeff == 0) {
            run++;
        } else {
            symbols[count].run = run;
            symbols[count].value = coeff;
            count++;

            run = 0;
        }
    }

    // If trailing zeros exist => EOB
    eob = (run > 0);

    return count;
}

// Decode RLE symbols back to a quantized block
void rle_decode_ac(
    const RLE* symbols,
    int count,
    int block[64]
) {
    // Initialize entire block to zero
    for (int i = 0; i < 64; i++) {
        block[i] = 0;
    }

    int zigzag_index = 1; // Start at AC coefficients (skiping DC)

    for (int i = 0; i < count; i++) {
        // Skip 'run' number of zeros
        zigzag_index += symbols[i].run;

        // Place the non-zero value
        if (zigzag_index < 64) {
            block[zigzag[zigzag_index]] = symbols[i].value;
            zigzag_index++;
        }
    }
    // Remaining coefficients stay zero (handled by EOB)
}

// ============================================================================
// DELTA ENCODING/DECODING
// ============================================================================
// Encode DC coefficients using (differences)
void encodeDC_DCDiff(
    const int* dc_coeffs,   // DC coefficient for each block
    int* dc_diffs,          // output: differences
    int num_blocks
) {
    int prevDC = 0;
    
    for (int i = 0; i < num_blocks; i++) {
        dc_diffs[i] = dc_coeffs[i] - prevDC;
        prevDC = dc_coeffs[i];
    }
}

// Decode DC coefficients from differences
void decodeDC_DCDiff(
    const int* dc_diffs,    // input: differences
    int* dc_coeffs,         // output: reconstructed DC coefficients
    int num_blocks
) {
    int prevDC = 0;
    
    for (int i = 0; i < num_blocks; i++) {
        dc_coeffs[i] = prevDC + dc_diffs[i];
        prevDC = dc_coeffs[i];
    }
}

// ============================================================================
// DCT ENCODING/DECODING WITH RLE AND DELTA
// ============================================================================
void encodeDCT(
    const float* input, 
    RLE* all_symbols,      // output: all RLE symbols
    int* dc_diffs,         // output: DC differences
    int* symbol_counts,    // output: number of symbols per block
    int& total_count,      // output: total number of symbols
    int width, 
    int height
) {
    float block[64];
    int qblock[64];
    RLE symbols[64];
    int count;
    bool eob;
    
    total_count = 0;
    int block_index = 0;
    int num_blocks = (width / 8) * (height / 8);
    int* dc_coeffs = new int[num_blocks];

    for (int by = 0; by < height; by += 8) {
        for (int bx = 0; bx < width; bx += 8) {

            // Extract 8x8 block
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++)
                    block[y * 8 + x] = input[(by + y) * width + (bx + x)];

            //  DCT 
            float* dct_block = dct2d(block, 8, 8);

            //  Quantization
            for (int y = 0; y < 8; y++) {
                for (int x = 0; x < 8; x++) {
                    float c = dct_block[y * 8 + x];
                    float quantized = roundf(c / Q50[y][x]);
                    qblock[y * 8 + x] = (int)quantized;
                }
            }
            
            //  Store DC coefficient (at position 0)
            dc_coeffs[block_index] = qblock[0];
            
            // RLE encoding on this block (AC only)
            count = rle_encode_ac(qblock, symbols, eob);
            
            // Store symbol count for this block
            symbol_counts[block_index] = count;
            block_index++;
            
            // Copy symbols to output array
            for (int i = 0; i < count; i++) {
                all_symbols[total_count++] = symbols[i];
            }

            delete[] dct_block;
        }
    }
    
    //  Apply delta encoding to DC coefficients
    encodeDC_DCDiff(dc_coeffs, dc_diffs, num_blocks);
    
    delete[] dc_coeffs;
}

void decodeDCT(
    RLE* all_symbols,
    int* dc_diffs,         // DC differences
    int* symbol_counts,    // number of symbols per block
    float* output,         // reconstructed image
    int width, 
    int height
    // float* ac_output
) {
    float block[64];
    int qblock[64];
    int symbol_offset = 0;
    int block_index = 0;
    
    int num_blocks = (width / 8) * (height / 8);
    int* dc_coeffs = new int[num_blocks];
    
    // Decode differences to get DC coefficients
    decodeDC_DCDiff(dc_diffs, dc_coeffs, num_blocks);

    for (int by = 0; by < height; by += 8) {
        for (int bx = 0; bx < width; bx += 8) {

            // RLE Decode: convert symbols to quantized block (AC only)
            int count = symbol_counts[block_index];
            rle_decode_ac(&all_symbols[symbol_offset], count, qblock);
            
            // Restore DC coefficient
            qblock[0] = dc_coeffs[block_index];
            
            // // Store all 64 coefficients (DC + AC) BEFORE incrementing block_index
            // int base = block_index * 64;
            
            symbol_offset += count;
            block_index++;
            
            // Inverse Quantization
            for (int y = 0; y < 8; y++) {
                for (int x = 0; x < 8; x++) {
                    block[y * 8 + x] = qblock[y * 8 + x] * Q50[y][x];
                }
            }
            
            // ac_output[base] = 0; // DC coefficient
            // for (int i = 1; i < 64; i++) {
            //     ac_output[base + i] = block[i];
            // }

            // IDCT
            float* idct_block = idct2d(block, 8, 8);

            // Store result
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++)
                    output[(by + y) * width + (bx + x)] = 
                        idct_block[y * 8 + x];

            delete[] idct_block;
        }
    }
    
    delete[] dc_coeffs;
}

// ============================================================================
// DC DIFF FILE HANDLING
// ============================================================================
// creating a text file containing successive differences between quantized DC terms of each block
void createDCDiffFile(
    int* dc_diffs,        // difference off DC coefficient from encodeDCT()
    const char* filename,   // output text file name
    int width,
    int height
) {
    ofstream file(filename);
    if (!file) {
        cerr << "Error opening file '" << filename << "' for writing." << endl;
        return;
    }
    // writing DC differences
    for (int i = 0; i < (width/8)*(height/8); i++) {
        file << dc_diffs[i] << endl;
    }

    file.close();
}

// reconstruct image from DC diff file
void readDCDiffFile(
    const char* filename,   // input text file name
    int* dc_diffs,         // output 32×32 image
    int width,
    int height
) {
    ifstream file(filename);
    if (!file) {
        cerr << "Error opening file '" << filename << "' for reading." << endl;
        return;
    }
// reading DC differences
    for (int i = 0; i < (width/8)*(height/8); i++) {
        file >> dc_diffs[i];
    }

    file.close();
}

// ============================================================================
// PDF COMPUTATION
// ============================================================================
// probability density function of RLE symbols (pdf)
void PDF(RLE* symbols, int symbol_counts, map<int, int>& p){
    //p = {{0 , 0}};
    //int value_prime;
    for(int i = 0; i < symbol_counts; i++){
        //value_prime = (symbols[i].value < 0) ? (abs(symbols[i].value)*2 - symbols[i].value) : (abs(symbols[i].value)*2);
        int value_prime = abs(symbols[i].value * 2) - (symbols[i].value < 0);
        value_prime = value_prime - 1;
        p[value_prime]++;
    }
    /*{
        if(p.find(symbols[i].value) != p.end()){
            p[symbols[i].value]++;
            p.at(0)+= symbols[i].run
        }
        else{
            p[symbols[i].value] = 1;
            p.at(0)+= symbols[i].run
        }
    }*/
}

// Save PDF data to for histogram visualization
void savePDFToFile(const map<int, int>& pdf, const char* filename) {
    ofstream file(filename);
    if (!file) {
        cerr << "Error opening file '" << filename << "' for writing." << endl;
        return;
    }
    
    // Write header
    file << "Value,Count" << endl;
    
    // Write data
    for (const auto& entry : pdf) {
        file << entry.first << "," << entry.second << endl;
    }
    
    file.close();
}


// ============================================================================
// GOLOMB CODING
// ============================================================================
// Golomb variable-length code (VLC)

string glob(int num){
    int binaryNum[32];
    string code = "";
    
    // Encode (num + 1) for Golomb coding
    int n = num + 1;
    
    // Counter for binary array
    int i = 0;
    while (n > 0) {
        // Storing remainder in binary
        binaryNum[i] = n % 2;
        n = n / 2;
        i++;
    }

    // Unary prefix: (i-1) zeros
    for (int j = 0; j < i - 1; j++){
            code += "0";
    }
    
    // Binary representation
    for (int m = i - 1; m >= 0; m--){
        if(binaryNum[m] == 0){
            code += "0";
        }
        else{
            code += "1";
        }
    }
    return code;
        
}

int inverseGlob(istream& in){
    int count = 0;
    char bit;
    
    // Read unary prefix (count zeros)
    while (in.get(bit)){
        if (bit == '0'){
            count++;
        }
        else if (bit == '1'){
            break;
        }
    }

    // Read binary part
    int value = 1 << count;
    for (int i = count - 1; i >= 0; i--){
        if (in.get(bit)){
            if (bit == '1'){
                value += (1 << i);
            }
        }
    }

    return value - 1; // subtract 1 to get original number
}
// ============================================================================
// MAIN FUNCTION FOR TESTING
int main() {
    // int block[64] = {
    //     100, 0, 0, 0, 5, 0, 0, 0,
    //     0,   0, 0, 0, 0, 0, 0, 0,
    //     0,   2, 0, 0, 0, 0, 0, 0,
    //     0,   0, 0, 2, 0, 0, 0, 0,
    //     0,   0, 0, 0, -3, 0, 0, 0,
    //     0,   0, 0, 2, 0, 0, 0, 0,
    //     0,   0, 0, 0, 0, 0, 0, 0,
    //     0, 0, 0, 0, -3, 0, 0, 0
    // };

    // RLE symbols[64];
    // bool eob;

    // int n = rle_encode_ac(block, symbols, eob);

    // for (int i = 0; i < n; i++) {
    //     cout << "(" << symbols[i].run << ", "
    //          << symbols[i].value << ")" << endl;
    // }

    // if (eob)
    //     cout << "EOB" << endl;
/////////////////////////////////////////////////////////////////////////////////////////////////////
    const int width = 256;
    const int height = 256;
    float* input_image = new float[width * height];
    // float* output_image = new float[width * height];
    const int num_blocks = (width / 8) * (height / 8);
    RLE* all_symbols = new RLE[num_blocks * 64]; // worst case
    int* dc_diffs = new int[num_blocks];
    int* symbol_counts = new int[num_blocks];
    int total_count;
    // float* ac_output = new float[num_blocks * 64];

    // // Load input image
    // load("D:/uni_vub/image and video/IVT-WPO/Session3/parrot_256x256.raw", input_image, width, height);

    // // Perform DCT encoding
    // encodeDCT(input_image, all_symbols, dc_diffs, symbol_counts, total_count, width, height);
    // // Store DC differences to file
    // createDCDiffFile(dc_diffs, "DCDiffs.txt", width, height);
    // // Read DC differences from file
    // readDCDiffFile("DCDiffs.txt", dc_diffs, width, height);
    // // Perform DCT decoding
    // decodeDCT(all_symbols, dc_diffs, symbol_counts, output_image, width, height);

    // // Store output image
    // store("DC_ACimage.bin", output_image, width, height);
    // // store("AC_coefficients.bin", ac_output, 256, 256);

//////////////////////////////////////////////////////////////////////////////////////////////////////
// printing pdf
    // map<int, int> p;
    // PDF(all_symbols, total_count, p);
    // cout << "PDF of RLE symbols:" << endl;
    // // for (const auto& map : p) {
    // //     cout << "Value: " << map.first << ", Count: " << map.second << endl;
    // // }

    // for(const auto& map : p){
    //     cout << map.first;
    //     for (int i = 0; i < map.second; i++)
    //         if(i % 10 == 0) cout << "#";
        
    //     cout << endl;
    // }

    // savePDFToFile(p, "pdf_file.txt");


    // delete[] input_image;
    // // delete[] output_image;
    // delete[] all_symbols;
    // delete[] dc_diffs;
    // delete[] symbol_counts;
    // // // delete[] ac_output;
/////////////////////////////////////////////////////////////////////////////
// golomb
    // int nums[] = {0, 1, 2, 3, 4, 5, 6};
    // string code;
    // for (int num : nums){
    //     code = glob(num);
    //     cout << "glob coded number for " << num << ": " << code << endl;
    //     // Simulate reading from a stream
    //     cout << inverseGlob(istringstream(code).seekg(0)) << " = " << num << endl;
    // }
////////////////////////////////////////////////////////////////////////////////////////
// testing the whole pipeline
// Load input image
    load("D:/uni_vub/image and video/IVT-WPO/Session3/parrot_256x256.raw", input_image, width, height);
    // Perform DCT encoding
    encodeDCT(input_image, all_symbols, dc_diffs, symbol_counts, total_count, width, height);
    // perform pdf
    // map<int, int> p;
    // PDF(all_symbols, total_count, p);

    // golomb coding
    stringstream DC_ss;
    stringstream AC_ss;
    for (int i = 0; i < (width/8)*(height/8); i++){
        // Transform DC diff to non-negative
        int dc_prime = abs(dc_diffs[i] * 2) - (dc_diffs[i] < 0);
        string code = glob(dc_prime);
        DC_ss << code;
    }
    cout << "DC Golomb coded stream length: " << DC_ss.str().length() << " bits" << endl;
    
    // Encode AC symbols
    for (int i = 0; i < total_count; i++){
        int value_prime = abs(all_symbols[i].value * 2) - (all_symbols[i].value < 0);
        string code = glob(value_prime);
        // adding run-length of zeros as well
        for (int j = 0; j < all_symbols[i].run; j++){
            AC_ss << glob(0); // golomb code for zero
        }
        AC_ss << code;
    }
    cout << "AC Golomb coded stream length: " << AC_ss.str().length() << " bits" << endl;
    
    // storing golomb coded stream to a file
    ofstream golomb_file("golomb_coded_stream.txt");
    golomb_file << DC_ss.str() << endl;
    golomb_file << AC_ss.str() << endl;
    golomb_file.close();

    // compression rate in bits per pixel at 50% JPEG quality
    int total_bits = DC_ss.str().length() + AC_ss.str().length();
    float bpp = static_cast<float>(total_bits) / (width * height);
    cout << "Compression rate: " << bpp << " bits per pixel" << endl;
    cout << "Compression ratio: " << (32.0f / bpp) << ":1" << endl;
    cout << "compression in percentage:" << (bpp / 32.0f) * 100 << "%" << endl;

    // reading golomb coded stream from a file
    ifstream golomb_infile("golomb_coded_stream.txt");
    string DC_stream;
    string AC_stream;
    getline(golomb_infile, DC_stream);
    getline(golomb_infile, AC_stream);
    golomb_infile.close();
    // decoding DC stream
    cout << "Decoding Golomb coded stream..." << endl;
    stringstream DC_instream(DC_stream);
    for (int i = 0; i < (width/8)*(height/8); i++){
        int dc_prime = inverseGlob(DC_instream);
        // Reverse the transformation
        if (dc_prime % 2 == 0){
            dc_diffs[i] = dc_prime / 2;
        }
        else{
            dc_diffs[i] = -(dc_prime + 1) / 2;
        }
    }
    cout << "Decoded DC differences from Golomb stream." << endl;
    // decoding AC stream
    stringstream AC_instream(AC_stream);
    int symbol_index = 0;
    for (int i = 0; i < (width/8)*(height/8); i++){
        int count = symbol_counts[i];
        for (int j = 0; j < count; j++){
            // read run-length of zeros
            int run = 0;
            while (true){
                int val = inverseGlob(AC_instream);
                if (val == 0){
                    run++;
                }
                else{
                    int value;
                    // reconstruct original value
                    if (val % 2 == 0){
                        value = val / 2;
                    }
                    else{
                        value = -(val + 1) / 2;
                    }
                    all_symbols[symbol_index].run = run;
                    all_symbols[symbol_index].value = value;
                    symbol_index++;
                    break;
                }
            }
        }
    }
    cout << "Decoded AC RLE symbols from Golomb stream." << endl;

    // Perform DCT decoding
    decodeDCT(all_symbols, dc_diffs, symbol_counts, input_image, width, height);

    // Store output image
    store("DC_ACimage_from_golomb.bin", input_image, width, height);

    delete[] input_image;
    // delete[] output_image;
    delete[] all_symbols;
    delete[] dc_diffs;
    delete[] symbol_counts;
    // delete[] ac_output;


    return 0;
}