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
    free(output);
    stbi_image_free(img);
    return 0;
}
