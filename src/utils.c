#include "utils.h"

#include "image_process.h"

#include <png.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int are_colors_equal(RGBColor color1, RGBColor color2)
{
	return (color1.red == color2.red && color1.green == color2.green && color1.blue == color2.blue);
}

int get_color_index(RGBColor *colors, int color_count, RGBColor target_color)
{
	if (colors == NULL || color_count <= 0)
		return -1;
	for (int i = 0; i < color_count; i++)
	{
		if (are_colors_equal(colors[i], target_color))
			return i;
	}
	return -1;
}

void png_error_handler(png_structp png_ptr, png_const_charp error_msg)
{
	fprintf(stderr, "libpng error: %s\n", error_msg);
	longjmp(png_jmpbuf(png_ptr), 1);
}

int load_png_file(const char *filename, png_bytep **image_data, png_uint_32 *width, png_uint_32 *height, int *color_type, int *bit_depth, png_colorp *palette, int *palette_size)
{
	if (!filename || !image_data || !width || !height || !color_type || !bit_depth)
	{
		fprintf(stderr, "Error: Invalid input parameters to load_png_file.\n");
		return 1;
	}

	FILE *file = fopen(filename, "rb");
	if (!file)
	{
		fprintf(stderr, "Error: Cannot open input file '%s'.\n", filename);
		return 1;
	}

	png_structp png_reader = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, png_error_handler, NULL);
	if (!png_reader)
	{
		fclose(file);
		fprintf(stderr, "Error: png_create_read_struct failed.\n");
		return 1;
	}

	png_infop info_reader = png_create_info_struct(png_reader);
	if (!info_reader)
	{
		fclose(file);
		png_destroy_read_struct(&png_reader, NULL, NULL);
		fprintf(stderr, "Error: png_create_info_struct failed.\n");
		return 1;
	}

	if (setjmp(png_jmpbuf(png_reader)))
	{
		fclose(file);
		png_destroy_read_struct(&png_reader, &info_reader, NULL);
		fprintf(stderr, "Error: libpng encountered an error while reading.\n");
		return 1;
	}

	png_init_io(png_reader, file);
	png_read_info(png_reader, info_reader);

	*width = png_get_image_width(png_reader, info_reader);
	*height = png_get_image_height(png_reader, info_reader);
	*color_type = png_get_color_type(png_reader, info_reader);
	*bit_depth = png_get_bit_depth(png_reader, info_reader);

	if (*bit_depth != 8)
	{
		fclose(file);
		png_destroy_read_struct(&png_reader, &info_reader, NULL);
		fprintf(stderr, "Error: Only 8-bit depth PNG is supported.\n");
		return 1;
	}

	if (*color_type != PNG_COLOR_TYPE_GRAY && *color_type != PNG_COLOR_TYPE_RGB && *color_type != PNG_COLOR_TYPE_PALETTE)
	{
		fclose(file);
		png_destroy_read_struct(&png_reader, &info_reader, NULL);
		fprintf(stderr, "Error: Unsupported color type.\n");
		return 1;
	}

	png_colorp palette_data = NULL;
	int palette_count = 0;
	if (*color_type == PNG_COLOR_TYPE_PALETTE)
	{
		if (!png_get_PLTE(png_reader, info_reader, &palette_data, &palette_count) || palette_count <= 0)
		{
			fclose(file);
			png_destroy_read_struct(&png_reader, &info_reader, NULL);
			fprintf(stderr, "Error: Palette image has no palette data.\n");
			return 1;
		}
	}

	png_read_update_info(png_reader, info_reader);

	*image_data = (png_bytep *)malloc(sizeof(png_bytep) * (*height));
	if (!*image_data)
	{
		fclose(file);
		png_destroy_read_struct(&png_reader, &info_reader, NULL);
		fprintf(stderr, "Error: Memory allocation for image rows failed.\n");
		return 1;
	}

	int row_bytes = (int)png_get_rowbytes(png_reader, info_reader);
	for (png_uint_32 y = 0; y < *height; y++)
	{
		(*image_data)[y] = (png_byte *)malloc(row_bytes);
		if (!(*image_data)[y])
		{
			fprintf(stderr, "Error: Memory allocation for row %u failed.\n", y);
			for (png_uint_32 cleanup_y = 0; cleanup_y < y; cleanup_y++)
			{
				free((*image_data)[cleanup_y]);
			}
			free(*image_data);
			fclose(file);
			png_destroy_read_struct(&png_reader, &info_reader, NULL);
			return 1;
		}
	}

	png_read_image(png_reader, *image_data);
	png_read_end(png_reader, info_reader);

	if (*color_type == PNG_COLOR_TYPE_PALETTE)
	{
		*palette = (png_colorp)malloc(sizeof(png_color) * palette_count);
		if (!*palette)
		{
			release_image_data(*image_data, *height);
			fclose(file);
			png_destroy_read_struct(&png_reader, &info_reader, NULL);
			fprintf(stderr, "Error: Memory allocation for palette failed.\n");
			return 1;
		}
		memcpy(*palette, palette_data, sizeof(png_color) * palette_count);
		*palette_size = palette_count;
	}
	else
	{
		*palette = NULL;
		*palette_size = 0;
	}

	png_destroy_read_struct(&png_reader, &info_reader, NULL);
	fclose(file);
	return 0;
}

int save_png_file(const char *filename, png_bytep *image_data, png_uint_32 width, png_uint_32 height, int color_type, int bit_depth, png_colorp palette, int palette_size)
{
	if (!filename || !image_data || width == 0 || height == 0)
	{
		fprintf(stderr, "Error: Invalid input parameters to save_png_file.\n");
		return 1;
	}

	FILE *file = fopen(filename, "wb");
	if (!file)
	{
		fprintf(stderr, "Error: Cannot open output file '%s'.\n", filename);
		return 1;
	}

	png_structp png_writer = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, png_error_handler, NULL);
	if (!png_writer)
	{
		fclose(file);
		fprintf(stderr, "Error: png_create_write_struct failed.\n");
		return 1;
	}

	png_infop info_writer = png_create_info_struct(png_writer);
	if (!info_writer)
	{
		fclose(file);
		png_destroy_write_struct(&png_writer, NULL);
		fprintf(stderr, "Error: png_create_info_struct failed.\n");
		return 1;
	}

	if (setjmp(png_jmpbuf(png_writer)))
	{
		fclose(file);
		png_destroy_write_struct(&png_writer, &info_writer);
		fprintf(stderr, "Error: libpng encountered an error while writing.\n");
		return 1;
	}

	png_init_io(png_writer, file);
	png_set_IHDR(png_writer, info_writer, width, height, bit_depth, color_type, PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);

	if (color_type == PNG_COLOR_TYPE_PALETTE && palette != NULL && palette_size > 0)
	{
		if (palette_size > 256)
		{
			fprintf(stderr, "Error: Palette size exceeds 256 colors.\n");
			fclose(file);
			png_destroy_write_struct(&png_writer, &info_writer);
			return 1;
		}
		png_set_PLTE(png_writer, info_writer, palette, palette_size);
	}

	png_write_info(png_writer, info_writer);
	png_write_image(png_writer, image_data);
	png_write_end(png_writer, info_writer);

	png_destroy_write_struct(&png_writer, &info_writer);
	fclose(file);
	return 0;
}

void release_image_data(png_bytep *image_data, png_uint_32 height)
{
	if (image_data)
	{
		for (png_uint_32 y = 0; y < height; y++)
		{
			if (image_data[y])
			{
				free(image_data[y]);
				image_data[y] = NULL;
			}
		}
		free(image_data);
		image_data = NULL;
	}
}

int write_image(const char *output_file, png_bytep *out_rows, png_uint_32 width, png_uint_32 height, int color_type, int bit_depth, png_colorp palette, int num_palette)
{
	return save_png_file(output_file, out_rows, width, height, color_type, bit_depth, palette, num_palette);
}
