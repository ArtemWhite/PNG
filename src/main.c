#include "image_process.h"
#include "utils.h"

#include <png.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
	if (argc != 3)
	{
		fprintf(stderr, "Usage: %s <input.png> <output.png>\n", argv[0]);
		return 1;
	}

	const char *input_file = argv[1];
	const char *output_file = argv[2];

	png_bytep *row_pointers = NULL;
	png_uint_32 width, height;
	int color_type, bit_depth;
	png_colorp palette = NULL;
	int num_palette = 0;

	if (load_png_file(input_file, &row_pointers, &width, &height, &color_type, &bit_depth, &palette, &num_palette) != 0)
	{
		return 1;
	}
	if (color_type == PNG_COLOR_TYPE_GRAY)
	{
		return process_grayscale_image(row_pointers, width, height, output_file);
	}
	else if (color_type == PNG_COLOR_TYPE_PALETTE)
	{
		return process_palette_based_image(row_pointers, width, height, palette, num_palette, output_file);
	}
	else if (color_type == PNG_COLOR_TYPE_RGB)
	{
		return process_rgb_based_image(row_pointers, width, height, output_file);
	}
	else
	{
		fprintf(stderr, "Error: Unsupported color type\n");
		release_image_data(row_pointers, height);
		return 1;
	}
}
