#include "image_process.h"

#include "utils.h"

#include <png.h>
#include <stdio.h>
#include <stdlib.h>

int process_grayscale_image(png_bytep *row_pointers, png_uint_32 width, png_uint_32 height, const char *output_file)
{
	png_bytep *out_rows = (png_bytep *)malloc(sizeof(png_bytep) * height);
	if (!out_rows)
	{
		release_image_data(row_pointers, height);
		fprintf(stderr, "Error: Memory allocation failed.\n");
		return 1;
	}

	for (png_uint_32 y = 0; y < height; y++)
	{
		out_rows[y] = (png_byte *)malloc(width * 3);
		png_bytep in_row = row_pointers[y];
		png_bytep out_row = out_rows[y];
		if (!out_rows[y])
		{
			fprintf(stderr, "Error: Memory allocation failed for row %u.\n", y);
			for (png_uint_32 cleanup_y = 0; cleanup_y < y; cleanup_y++)
			{
				free(out_rows[cleanup_y]);
			}
			free(out_rows);
			return 1;
		}

		for (png_uint_32 x = 0; x < width; x++)
		{
			png_byte g = in_row[x];
			out_row[x * 3 + 0] = g;
			out_row[x * 3 + 1] = g;
			out_row[x * 3 + 2] = g;
		}
	}

	release_image_data(row_pointers, height);

	if (write_image(output_file, out_rows, width, height, PNG_COLOR_TYPE_RGB, 8, NULL, 0) != 0)
	{
		release_image_data(out_rows, height);
		return 1;
	}

	for (png_uint_32 y = 0; y < height; y++)
	{
		free(out_rows[y]);
	}
	free(out_rows);

	return 0;
}

int process_palette_based_image(png_bytep *row_pointers, png_uint_32 width, png_uint_32 height, png_colorp palette, int num_palette, const char *output_file)
{
	png_bytep *out_rows = (png_bytep *)malloc(sizeof(png_bytep) * height);
	if (!out_rows)
	{
		release_image_data(row_pointers, height);
		fprintf(stderr, "Error: Memory allocation failed.\n");
		return 1;
	}

	for (png_uint_32 y = 0; y < height; y++)
	{
		out_rows[y] = (png_byte *)malloc(width * 3);
		png_bytep in_row = row_pointers[y];
		png_bytep out_row = out_rows[y];
		for (png_uint_32 x = 0; x < width; x++)
		{
			png_byte id = in_row[x];
			png_color c = palette[id];
			out_row[x * 3 + 0] = c.red;
			out_row[x * 3 + 1] = c.green;
			out_row[x * 3 + 2] = c.blue;
		}
	}

	release_image_data(row_pointers, height);

	if (write_image(output_file, out_rows, width, height, PNG_COLOR_TYPE_RGB, 8, NULL, 0) != 0)
	{
		release_image_data(out_rows, height);
		return 1;
	}

	release_image_data(out_rows, height);
	return 0;
}

int process_rgb_based_image(png_bytep *row_pointers, png_uint_32 width, png_uint_32 height, const char *output_file)
{
	int is_grayscale = is_rgb_image_grayscale(row_pointers, width, height);

	if (is_grayscale)
	{
		return process_grayscale_image(row_pointers, width, height, output_file);
	}
	else
	{
		return generate_palette_image(row_pointers, width, height, output_file);
	}
}

int is_rgb_image_grayscale(png_bytep *row_pointers, png_uint_32 width, png_uint_32 height)
{
	for (png_uint_32 y = 0; y < height; y++)
	{
		png_bytep row = row_pointers[y];
		for (png_uint_32 x = 0; x < width; x++)
		{
			png_byte r = row[x * 3 + 0];
			png_byte g = row[x * 3 + 1];
			png_byte b = row[x * 3 + 2];
			if (r != g || g != b)
			{
				return 0;
			}
		}
	}
	return 1;
}

int generate_palette_image(png_bytep *row_pointers, png_uint_32 width, png_uint_32 height, const char *output_file)
{
	RGBColor *colors = NULL;
	int color_count = 0;
	int capacity = 0;

	for (png_uint_32 y = 0; y < height; y++)
	{
		png_bytep row = row_pointers[y];
		for (png_uint_32 x = 0; x < width; x++)
		{
			RGBColor c = { row[x * 3 + 0], row[x * 3 + 1], row[x * 3 + 2] };
			int id = get_color_index(colors, color_count, c);
			if (id < 0)
			{
				if (color_count == capacity)
				{
					capacity = (capacity == 0) ? 256 : capacity * 2;
					RGBColor *tmp = (RGBColor *)realloc(colors, sizeof(RGBColor) * capacity);
					if (!tmp)
					{
						release_image_data(row_pointers, height);
						free(colors);
						fprintf(stderr, "Error: Memory allocation failed.\n");
						return 1;
					}
					colors = tmp;
				}
				colors[color_count++] = c;

				if (color_count > 256)
				{
					release_image_data(row_pointers, height);
					free(colors);
					fprintf(stderr, "Error: More than 256 unique colors.\n");
					return 1;
				}
			}
		}
	}

	png_color *out_palette = (png_color *)malloc(sizeof(png_color) * color_count);
	if (!out_palette)
	{
		release_image_data(row_pointers, height);
		free(colors);
		fprintf(stderr, "Error: Memory allocation failed.\n");
		return 1;
	}

	for (int i = 0; i < color_count; i++)
	{
		out_palette[i].red = colors[i].red;
		out_palette[i].green = colors[i].green;
		out_palette[i].blue = colors[i].blue;
	}

	png_bytep *out_rows = (png_bytep *)malloc(sizeof(png_bytep) * height);
	if (!out_rows)
	{
		release_image_data(row_pointers, height);
		free(colors);
		free(out_palette);
		fprintf(stderr, "Error: Memory allocation failed.\n");
		return 1;
	}

	for (png_uint_32 y = 0; y < height; y++)
	{
		out_rows[y] = (png_byte *)malloc(width);
		png_bytep in_row = row_pointers[y];
		png_bytep out_row = out_rows[y];
		for (png_uint_32 x = 0; x < width; x++)
		{
			RGBColor c = { in_row[x * 3 + 0], in_row[x * 3 + 1], in_row[x * 3 + 2] };
			int id = get_color_index(colors, color_count, c);
			out_row[x] = (png_byte)id;
		}
	}

	release_image_data(row_pointers, height);
	free(colors);

	if (write_image(output_file, out_rows, width, height, PNG_COLOR_TYPE_PALETTE, 8, out_palette, color_count) != 0)
	{
		release_image_data(out_rows, height);
		free(out_palette);
		return 1;
	}

	release_image_data(out_rows, height);
	free(out_palette);
	return 0;
}
