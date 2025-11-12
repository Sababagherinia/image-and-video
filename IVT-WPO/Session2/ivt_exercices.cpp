// Image and Video Technology, Colas Schretter <colas.schretter@vub.be>
// This example program compares the C syntax for linear and multidimensional arrays
// Compilation: g++ -Wall -Wextra -pedantic -o ivt ivt_exercises.cpp

#include <fstream>
#include <iostream>
#include <cmath>
using namespace std;

constexpr float PI = 3.141592f;
// storing images in memory with a one-dimensional array
float *create_image(const int height, const int width) {
    // dynamic memory allocation of a one-dimensional array
    float *image = new float[height * width];

    // fill in some values
    for(int y = 0; y < height; y++)
        for(int x = 0; x < width; x++)
            image[y * width + x] = x + y * width;

    // return the pointer to the first image element
    return image;
}

// storing images in memory with a two-dimensional array
float (*create_image(const int height))[256] {
    // dynamic memory allocation of a two-dimensional array
    float (*image)[256] = new float[height][256];

    // fill in some values
    for(int y = 0; y < height; y++)
        for(int x = 0; x < 256; x++)
            image[y][x] = x + y * 256;

    // return the pointer to the first image element
    return image;
}

// generating in memory a 256*256 image I(x,y) with grayscale values
float (*create_gray_image())[256] {
float (*I)[256] = new float[256][256];
    for (int y=0; y<256; y++) {
        for (int x=0; x<256; x++) {
            I[y][x] = 0.5 + 0.5*cos(x*PI/32)*cos(y*PI/64);
        }
    }
    return I;
}

// storing function to read my image and write into a binary file 32 bits floats
// store image: write width*height floats (32-bit) in raster order to a binary file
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

// MSE function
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

    // // create a gray image (256x256)
    // float (*grayImage)[256] = create_gray_image();

    // // create a two-dimensional array of 320x256 pixels
    // float (*image2D)[256] = create_image(320);

    // // create a one-dimensional array containing 81920
    // float *image1D = create_image(320,256);

    // // access to a specific pixel using the 2D and 1D arrays
    // const int y = 7, x = 5;
    // cout << "the value of element at row number " << y << " and column number " << x << " is " << image2D[y][x] << endl;
    // cout << "the value of element at row number " << y << " and column number " << x << " is " << image1D[y * 256 + x] << endl;
    // cout << "the value of element at row number " << y << " and column number " << x << " is " << grayImage[y][x] << endl;

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// store images to binary files
    // // write images to binary files (32-bit float, raster order)
    // // grayImage is a 256x256 image; take address of first element
    // if (store("grayImage.bin", &grayImage[0][0], 256, 256) != 0) {
    //     cerr << "Failed to store grayImage.bin" << endl;
    // }

    // // image2D: height=320, width=256
    // if (store("image2D.bin", &image2D[0][0], 256, 320) != 0) {
    //     cerr << "Failed to store image2D.bin" << endl;
    // }

    // // image1D is already a contiguous 1D buffer with width=256, height=320
    // if (store("image1D.bin", image1D, 256, 320) != 0) {
    //     cerr << "Failed to store image1D.bin" << endl;
    // }

    // // free the dynamic memory allocations
    // delete [] image2D;
    // delete [] image1D;
    // delete [] grayImage;

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    // // Example of loading two images from disk, multiplying them pixel by pixel and storing the result
    // float *parrot_im = new float[256 * 256];
    // float *cosine_im = new float[256 * 256];
    // float *image = new float[256 * 256];

    // // Example: load an image from disk and get the returned buffer
    // load("parrot_256x256.raw", parrot_im, 256, 256);
    // load("grayImage.bin", cosine_im, 256, 256);
    // // multiplying two loaded images pixel by pixel and store the result in 'image'
    // for (int y = 0; y < 256; y++) {
    //     for (int x = 0; x < 256; x++) {
    //         image[y * 256 + x] = parrot_im[y * 256 + x] * cosine_im[y * 256 + x];
    //     }
    // }
    // cout << "pixel (7,5) = " << image[7 * 256 + 5] << endl;
    // cout << "pixel (7,5) parrot= " << parrot_im[7 * 256 + 5] << endl;
    // cout << "pixel (7,5) cosine= " << cosine_im[7 * 256 + 5] << endl;
    // store("multiplied_image.bin", image, 256, 256);
    // delete [] image;
    // delete [] parrot_im;
    // delete [] cosine_im;
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// testing the MSE and PSNR
        float *original = new float[256 * 256];
        float *noisy = new float[256 * 256];
    
        // Load original and noisy images
        load("parrot_256x256.raw", original, 256, 256);
        load("Noisy-image-0.55.raw", noisy, 256, 256);
    
        // Compute MSE
        float mse = MSE(original, noisy, 256, 256);
        if (mse >= 0.0f) {
            cout << "MSE between original and noisy image: " << mse << endl;
        }
        // compute PSNR
        float psnr = PSNR(original, noisy, 256, 256, 255.0f);
        if (psnr >= 0.0f) {
            cout << "PSNR between original and noisy image: " << psnr << " dB" << endl;
        }
        delete [] original;
        delete [] noisy;

	return EXIT_SUCCESS;
}
