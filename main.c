#include <stdio.h>
#include <float.h>
#include <stdbool.h>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#define max(a,b) (((a) > (b)) ? (a) : (b))
#define min(a,b) (((a) < (b)) ? (a) : (b))

void apply_energy_sobel(unsigned char* output, unsigned char* input, int width, int height, int channels)
{
    int gx[3][3] = {
        {-1, 0, 1},
        {-2, 0, 2},
        {-1, 0, 1}
    };
    int gy[3][3] = {
        {-1, -2, -1},
        { 0,  0,  0},
        { 1,  2,  1}
    };

    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < (width * channels); x += channels)
        {
            float sumx = 0, sumy = 0;
            if ((channels <= x && x < (width * channels) - channels) && (1 <= y && y < height - 1))
            {
                for (int ky = -1; ky <= 1; ky++)
                {
                    for (int kx = -1; kx <= 1; kx++)
                    {
                        float r = input[(y + ky) * (width * channels) + (x + kx + 0)];
                        float g = input[(y + ky) * (width * channels) + (x + kx + 1)];
                        float b = input[(y + ky) * (width * channels) + (x + kx + 2)];
                        float grey = 0.299f * r + 0.587f * g + 0.114f * b;
                        sumx += gx[ky + 1][kx + 1] * grey;
                        sumy += gy[ky + 1][kx + 1] * grey;
                    }
                }
            }
            int mag = (int)sqrt(sumx * sumx + sumy * sumy);
            if (mag > 255) mag = 255;
            if (mag < 0) mag = 0;
            output[y * (width * channels) + x + 0] = (unsigned char)mag;
            output[y * (width * channels) + x + 1] = (unsigned char)mag;
            output[y * (width * channels) + x + 2] = (unsigned char)mag;
        }
    }
}
#define SEAM_COUNT 10

bool compute_seams(unsigned char* image, int width, int height, int channels)
{
    float* energy = (float*)malloc(width * height * sizeof(float));
    if (!energy) return false;

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int idx = (y * width + x) * channels;
            unsigned char r = image[idx + 0];
            unsigned char g = image[idx + 1];
            unsigned char b = image[idx + 2];
            energy[y * width + x] = 0.299f * r + 0.587f * g + 0.114f * b;
        }
    }

    float* dp = (float*)malloc(width * height * sizeof(float));
    if (!dp) return 1;
    memcpy(dp, energy, width * height * sizeof(float));

    for (int y = 1; y < height; y++) {
        for (int x = 0; x < width; x++) {
            float min_above = dp[(y - 1) * width + x];
            if (x > 0)               min_above = fminf(min_above, dp[(y - 1) * width + (x - 1)]);
            if (x < width - 1)       min_above = fminf(min_above, dp[(y - 1) * width + (x + 1)]);
            dp[y * width + x] += min_above;
        }
    }

    int min_indices[SEAM_COUNT];
    float min_values[SEAM_COUNT];
    for (int i = 0; i < SEAM_COUNT; i++) {
        min_values[i] = FLT_MAX;
        min_indices[i] = 0;
    }
    for (int x = 0; x < width; x++) {
        float val = dp[(height - 1) * width + x];
        for (int i = 0; i < SEAM_COUNT; i++) {
            if (val < min_values[i]) {
                // Shift larger values right
                for (int j = SEAM_COUNT - 1; j > i; j--) {
                    min_values[j] = min_values[j - 1];
                    min_indices[j] = min_indices[j - 1];
                }
                min_values[i] = val;
                min_indices[i] = x;
                break;
            }
        }
    }

    for (int s = 0; s < SEAM_COUNT; s++) {
        int* seam = (int*)malloc(height * sizeof(int));
        if (!seam) continue;

        seam[height - 1] = min_indices[s];

        for (int y = height - 2; y >= 0; y--) {
            int prev_x = seam[y + 1];
            int best_x = prev_x;
            float best_val = dp[y * width + prev_x];

            if (prev_x > 0 && dp[y * width + (prev_x - 1)] < best_val) {
                best_val = dp[y * width + (prev_x - 1)];
                best_x = prev_x - 1;
            }
            if (prev_x < width - 1 && dp[y * width + (prev_x + 1)] < best_val) {
                best_val = dp[y * width + (prev_x + 1)];
                best_x = prev_x + 1;
            }
            seam[y] = best_x;
        }

        for (int y = 0; y < height; y++) {
            int x = seam[y];
            int idx = (y * width + x) * channels;
            image[idx + 0] = 255;
            image[idx + 1] = 0;
            image[idx + 2] = 0;
        }
        free(seam);
    }

    free(dp);
    free(energy);
}
int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        printf("input image was not provided\n");
        return 1;
    }
    const char* image_path = argv[1];
    int width, height, channels;
    unsigned char *img = stbi_load(image_path, &width, &height, &channels, 0);
    if (!img) 
    {
        printf("Error in loading the image\n");
        return 1;
    }
    printf("Width: %d\nHeight: %d\nChannels: %d\n", width, height, channels);
    
    unsigned char* output = (unsigned char*)malloc(width * height * channels);
    if (!output) return 1;

    apply_energy_sobel(output, img, width, height, channels);
    stbi_write_png("./images/sobel.png", width, height, channels, output, width * channels);

    compute_seams(img, width, height, channels);
    stbi_write_png("./images/output.png", width, height, channels, img, width * channels);

    free(output);
    stbi_image_free(img);
    return 0;
}
