#ifndef UTILS_H
#define UTILS_H

#include "image_process.h"

#include <png.h>

int are_colors_equal(RGBColor color1, RGBColor color2);
int get_color_index(RGBColor *colors, int color_count, RGBColor target_color);
void png_error_handler(png_structp png_ptr, png_const_charp error_msg);
int load_png_file(const char *filename, png_bytep **image_data, png_uint_32 *width, png_uint_32 *height, int *color_type, int *bit_depth, png_colorp *palette, int *palette_size);
int save_png_file(const char *filename, png_bytep *image_data, png_uint_32 width, png_uint_32 height, int color_type, int bit_depth, png_colorp palette, int palette_size);
void release_image_data(png_bytep *image_data, png_uint_32 height);
int write_image(const char *output_file, png_bytep *out_rows, png_uint_32 width, png_uint_32 height, int color_type, int bit_depth, png_colorp palette, int num_palette);

#endif
