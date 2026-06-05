#ifndef IMAGE_PROCESSING_H
#define IMAGE_PROCESSING_H

#include <png.h>

typedef struct
{
	png_byte red, green, blue;
} RGBColor;

int process_grayscale_image(png_bytep *row_pointers, png_uint_32 width, png_uint_32 height, const char *output_file);
int process_palette_based_image(png_bytep *row_pointers, png_uint_32 width, png_uint_32 height, png_colorp palette, int num_palette, const char *output_file);
int process_rgb_based_image(png_bytep *row_pointers, png_uint_32 width, png_uint_32 height, const char *output_file);
int is_rgb_image_grayscale(png_bytep *row_pointers, png_uint_32 width, png_uint_32 height);
int generate_palette_image(png_bytep *row_pointers, png_uint_32 width, png_uint_32 height, const char *output_file);

#endif
