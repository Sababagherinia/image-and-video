// example of orthogonal matrix creation
// Compilation: g++ -Wall -Wextra -pedantic -o orthogonal_matrix orthogonal-matrix.cpp

# include <iostream>
# include <cmath>
# include <fstream>
using namespace std;

// Function to create an orthogonal matrix containing all DCT basis vectors in 1D
float (*create_orthogonal_matrix(const int N))[256] {
    // Dynamic memory allocation of a 2D array
    float (*matrix)[256] = new float[N][256];

    float PI = 3.141592f;
    for (int k = 0; k < N; ++k) {
        for (int n = 0; n < N; ++n) {
            matrix[k][n] = cos(k*(PI/N)*(n+0.5f));
        }
    }
    return matrix;
}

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

// Normalize all basis vectors to get the orthonormal DCT-II variant used in JPEG
float (*DCT_II(float (*matrix)[256], const int N))[256] {
    // Compute the Euclidean length of all basis vectors
    for (int k = 0; k < N; ++k) {
        float norm = 0.0f;
        for (int n = 0; n < N; ++n) {
            norm += matrix[k][n] * matrix[k][n];
        }
        norm = sqrt(norm);
        // Normalize the basis vector
        for (int n = 0; n < N; ++n) {
            matrix[k][n] /= norm;
        }
    }
    return matrix;
}

// transpose function to compute the inverse DCT
float (*transpose(float (*matrix)[256], const int N))[256]{
    float (*transposed)[256] = new float[N][256];
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            transposed[j][i] = matrix[i][j];
        }
    }
    return transposed;
}

// multiply function
float (*multiply(float (*A)[256], float (*B)[256], const int N))[256] {
    float (*result)[256] = new float[N][256];
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            //result[i][j] = 0.0f;
            double sum = 0.0;
            for (int k = 0; k < N; ++k) {
                //result[i][j] += A[i][k] * B[k][j];
                sum += A[i][k] * B[k][j];
            }
            result[i][j] = sum;
        }
    }
    return result;
}


int main() {
    const int N = 256;
    // // Create the orthogonal matrix
    float (*A)[256] = create_orthogonal_matrix(N);
    float (*A_normalized)[256] = DCT_II(A, N);

    float (*B)[256] = transpose(A_normalized, N);
    float (*I)[256] = multiply(A_normalized, B, N);

    store("I-image.bin", I, N, N);


    // for (int i = 0; i < 4; ++i){
    //     for(int j=0; j< 4; ++j){
    //         cout << I[i][j] << " ";
    //     }
    //     cout << endl;
    // }

    // Verify that A * A^T = I (identity matrix)
    bool isIdentity = true;
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            if (i == j) {
                if (fabs(I[i][j] - 1.0f) > 1e-5f) {
                    isIdentity = false;
                    break;
                }
            } else {
                if (fabs(I[i][j]) > 1e-5f) {
                    isIdentity = false;
                    break;
                }
            }
        }
    }
    if(!isIdentity){
        cout << "not identity matrix" << endl;
    }

    // // Store the orthogonal matrix to a binary file for visualization
    // store("orthogonal_matrix_DCT_II.bin", &A[0][0], N, N);
    
    // // Free the dynamically allocated memory
    delete[] A;
    delete[] B;
    delete[] I;
    delete[] A_normalized;

    return 0;
}