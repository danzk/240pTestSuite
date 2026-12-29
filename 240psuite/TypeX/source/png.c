/* 
 * 240p Test Suite
 * Copyright (C)2014-2026 Artemio Urbina
 *
 * This file is part of the 240p Test Suite
 *
 * The 240p Test Suite is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * The 240p Test Suite is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with 240p Test Suite; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

/*
 * Reads the kinds of PNG found in the textures folder: not interlaced, up to 
 * 8 bits per channel. The colors are used exactly as stored, gamma and color
 * profile information is ignored on purpose.
 */

#include "png.h"
#include <zlib.h>

static u32 Get32(const u8 *p)
{
	return ((u32)p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
}

static int Paeth(int a, int b, int c)
{
	int pa = abs(b - c), pb = abs(a - c), pc = abs(a + b - 2*c);

	if(pa <= pb && pa <= pc)
		return a;
	return pb <= pc ? b : c;
}

static int Unfilter(u8 *raw, int stride, int height, int bpp)
{
	int x = 0, y = 0;
	u8	*prev = NULL;

	for(y = 0; y < height; y++)
	{
		u8	filter = raw[y*(stride + 1)];
		u8	*line = raw + y*(stride + 1) + 1;

		if(filter > 4)
			return 0;

		for(x = 0; x < stride; x++)
		{
			int a = x >= bpp ? line[x - bpp] : 0;
			int b = prev ? prev[x] : 0;
			int c = prev && x >= bpp ? prev[x - bpp] : 0;

			switch(filter)
			{
				case 1:
					line[x] += a;
					break;
				case 2:
					line[x] += b;
					break;
				case 3:
					line[x] += (a + b)/2;
					break;
				case 4:
					line[x] += Paeth(a, b, c);
					break;
			}
		}
		prev = line;
	}
	return 1;
}

u32 *DecodePNG(const u8 *data, u32 size, int *width, int *height)
{
	static const u8 signature[8] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n' };
	static const int channels[7] = { 1, 0, 3, 1, 2, 0, 4 };
	u32			pos = 8, packedSize = 0, *out = NULL, palette[256];
	int			w = 0, h = 0, depth = 0, type = 0, i = 0, x = 0, y = 0, stride = 0, ch = 0, ok = 0;
	u8			*packed = NULL, *raw = NULL;
	uLongf		rawSize = 0;

	if(size < 8 || memcmp(data, signature, 8) != 0)
		return NULL;

	for(i = 0; i < 256; i++)
		palette[i] = 0xff000000;

	packed = (u8*)malloc(size);
	if(!packed)
		return NULL;

	while(size - pos >= 12)
	{
		u32			len = Get32(data + pos);
		const u8	*id = data + pos + 4, *chunk = data + pos + 8;

		if(len > size - pos - 12)
			break;

		if(!memcmp(id, "IHDR", 4) && len >= 13)
		{
			w = Get32(chunk);
			h = Get32(chunk + 4);
			depth = chunk[8];
			type = chunk[9];
			if(w < 1 || h < 1 || w > 4096 || h > 4096 || type > 6 || !channels[type] || 
				(depth != 1 && depth != 2 && depth != 4 && depth != 8) || chunk[12])
				break;
			ch = channels[type];
		}
		if(!memcmp(id, "PLTE", 4))
		{
			for(i = 0; i < (int)len/3 && i < 256; i++)
				palette[i] = (palette[i] & 0xff000000) | (chunk[i*3] << 16) | (chunk[i*3+1] << 8) | chunk[i*3+2];
		}
		if(!memcmp(id, "tRNS", 4) && type == 3)
		{
			for(i = 0; i < (int)len && i < 256; i++)
				palette[i] = (palette[i] & 0x00ffffff) | ((u32)chunk[i] << 24);
		}
		if(!memcmp(id, "IDAT", 4))
		{
			memcpy(packed + packedSize, chunk, len);
			packedSize += len;
		}
		if(!memcmp(id, "IEND", 4))
		{
			ok = ch != 0;
			break;
		}
		pos += len + 12;
	}

	if(ok)
	{
		stride = (w*ch*depth + 7)/8;
		rawSize = (stride + 1)*h;
		raw = (u8*)malloc(rawSize);
		out = (u32*)malloc(w*h*sizeof(u32));
		ok = raw && out && uncompress(raw, &rawSize, packed, packedSize) == Z_OK && 
			rawSize == (uLongf)(stride + 1)*h && Unfilter(raw, stride, h, ch*depth < 8 ? 1 : ch*depth/8);
	}

	for(y = 0; ok && y < h; y++)
	{
		const u8 *line = raw + y*(stride + 1) + 1;

		for(x = 0; x < w; x++)
		{
			const u8	*p = line + x*ch;
			u32			v = 0;

			if(depth < 8)	// only palette and gray can have these
				v = (line[x*depth/8] >> (8 - depth - (x*depth)%8)) & ((1 << depth) - 1);
			else
				v = p[0];

			switch(type)
			{
				case 0:
					v = 0xff000000 | (v*255/((1 << depth) - 1))*0x010101;
					break;
				case 2:
					v = 0xff000000 | (p[0] << 16) | (p[1] << 8) | p[2];
					break;
				case 3:
					v = palette[v];
					break;
				case 4:
					v = ((u32)p[1] << 24) | p[0]*0x010101;
					break;
				case 6:
					v = ((u32)p[3] << 24) | (p[0] << 16) | (p[1] << 8) | p[2];
					break;
			}
			out[y*w + x] = v;
		}
	}

	free(packed);
	free(raw);
	if(!ok)
	{
		free(out);
		return NULL;
	}

	*width = w;
	*height = h;
	return out;
}

static void Put32(u8 *p, u32 v)
{
	p[0] = v >> 24;
	p[1] = v >> 16;
	p[2] = v >> 8;
	p[3] = v;
}

static int WriteChunk(FILE *file, const char *id, const u8 *data, u32 len)
{
	u8	head[8], tail[4];
	u32	crc = 0;

	Put32(head, len);
	memcpy(head + 4, id, 4);
	crc = crc32(0, head + 4, 4);
	if(len)
		crc = crc32(crc, data, len);
	Put32(tail, crc);

	return fwrite(head, 1, 8, file) == 8 && fwrite(data, 1, len, file) == len && 
			fwrite(tail, 1, 4, file) == 4;
}

int SavePNG(const char *filename, const u32 *argb, int width, int height)
{
	static const u8 signature[8] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n' };
	u32		stride = width*3 + 1;
	uLongf	packedSize = compressBound(stride*height);
	u8		head[13], *raw = NULL, *packed = NULL;
	int		x = 0, y = 0, ok = 0;
	FILE	*file = NULL;

	raw = (u8*)malloc(stride*height);
	packed = (u8*)malloc(packedSize);
	if(raw && packed)
	{
		for(y = 0; y < height; y++)
		{
			u8 *p = raw + y*stride;

			*p++ = 0;
			for(x = 0; x < width; x++)
			{
				u32 v = argb[y*width + x];

				*p++ = v >> 16;
				*p++ = v >> 8;
				*p++ = v;
			}
		}
		ok = compress(packed, &packedSize, raw, stride*height) == Z_OK;
	}

	if(ok)
		file = fopen(filename, "wb");
	if(file)
	{
		Put32(head, width);
		Put32(head + 4, height);
		head[8] = 8;
		head[9] = 2;
		head[10] = head[11] = head[12] = 0;
		ok = fwrite(signature, 1, 8, file) == 8 && WriteChunk(file, "IHDR", head, 13) &&
			WriteChunk(file, "IDAT", packed, packedSize) && WriteChunk(file, "IEND", NULL, 0);
		ok = fclose(file) == 0 && ok;
	}
	else
		ok = 0;

	free(raw);
	free(packed);
	return ok;
}
