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

/*---------------------------------------------------------------------------------

	Image Functions

---------------------------------------------------------------------------------*/

#define COBJMACROS
#include "image.h"
#include "png.h"
#include <d3d9.h>
#include <math.h>

// Quads that share a texture go to the card together, a help page has over
// a thousand of them
#define MAX_QUADS	1024
#define VERTEX_FVF	(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1)

typedef struct {
	float	x, y, z, rhw;
	DWORD	color;
	float	u, v;
} vertex;

struct texture_st {
	IDirect3DTexture9	*data;
	int					w;
	int					h;
	float				uscale;		// textures are padded to a power of two
	float				vscale;
	u8					owned;		// belongs to a single image
};

static IDirect3DDevice9		*device = NULL;
static struct texture_st	textures[NUM_TEXTURES];

static vertex				quads[MAX_QUADS*6];
static int					numQuads = 0;
static IDirect3DTexture9	*quadTexture = NULL;

static float	viewX = 0, viewY = 0, viewScale = 1;

void InitImages(IDirect3DDevice9 *dev)
{
	device = dev;
}

void EndImages()
{
	int i = 0;

	for(i = 0; i < NUM_TEXTURES; i++)
	{
		if(textures[i].data)
			IDirect3DTexture9_Release(textures[i].data);
		textures[i].data = NULL;
	}
	device = NULL;
}

void SetDrawView(float x, float y, float scale)
{
	viewX = x;
	viewY = y;
	viewScale = scale;
}

/********************************************************/
/* Drawing */

void FlushImages()
{
	if(numQuads && device)
	{
		IDirect3DDevice9_SetFVF(device, VERTEX_FVF);
		IDirect3DDevice9_SetTexture(device, 0, (IDirect3DBaseTexture9*)quadTexture);
		IDirect3DDevice9_DrawPrimitiveUP(device, D3DPT_TRIANGLELIST, numQuads*2, quads, sizeof(vertex));
	}
	numQuads = 0;
	quadTexture = NULL;
}

// Corners are top left, top right, bottom right, bottom left. Direct3D 9 has the
// center of the pixels at whole coordinates, hence the half pixel offset.
static void AddQuad(IDirect3DTexture9 *tex, const float *px, const float *py, 
					float u1, float v1, float u2, float v2, DWORD color)
{
	static const int order[6] = { 0, 1, 2, 0, 2, 3 };
	const float	u[4] = { u1, u2, u2, u1 }, v[4] = { v1, v1, v2, v2 };
	vertex		*out = NULL;
	int			i = 0;

	if(numQuads == MAX_QUADS || tex != quadTexture)
		FlushImages();

	quadTexture = tex;
	out = quads + numQuads*6;
	for(i = 0; i < 6; i++, out++)
	{
		int c = order[i];

		out->x = px[c] - 0.5f;
		out->y = py[c] - 0.5f;
		out->z = 0;
		out->rhw = 1;
		out->color = color;
		out->u = u[c];
		out->v = v[c];
	}
	numQuads ++;
}

void DrawTextureQuad(IDirect3DTexture9 *tex, float x, float y, float w, float h, 
						float u2, float v2, DWORD color)
{
	const float	px[4] = { x, x + w, x + w, x }, py[4] = { y, y, y + h, y + h };

	AddQuad(tex, px, py, 0, 0, u2, v2, color);
	FlushImages();
}

static void DrawQuad(ImagePtr image, float *px, float *py)
{
	int i = 0;

	if(!image->wholeScreen)
	{
		for(i = 0; i < 4; i++)
		{
			px[i] = viewX + px[i]*viewScale;
			py[i] = viewY + py[i]*viewScale;
		}
	}

	AddQuad(image->tex->data, px, py, 
			image->u1*image->tex->uscale, image->v1*image->tex->vscale, 
			image->u2*image->tex->uscale, image->v2*image->tex->vscale,
			D3DCOLOR_ARGB(image->alpha, image->r, image->g, image->b));
}

void DrawImage(ImagePtr image)
{
	float x, y, w, h;

	if(!image)
		return;

	x = image->x;
	y = image->y;
	w = image->w;
	h = image->h;

	if(image->wholeScreen)
	{
		// The mode can change while a captured screen is being shown
		int	view = SetView(VIEW_PATTERN);

		w = dW;
		h = dH;
		SetView(view);
	}

	{
		float px[4] = { x, x + w, x + w, x }, py[4] = { y, y, y + h, y + h };

		DrawQuad(image, px, py);
	}
}

void DrawImageRotate(ImagePtr image, float angle)
{
	float	x, y, w, h, s, c, px[4], py[4];
	int		i = 0;

	if(!image)
		return;

	w = image->w/2;
	h = image->h/2;
	x = image->x + w;
	y = image->y + h;
	s = sinf(angle*(float)M_PI/180.0f);
	c = cosf(angle*(float)M_PI/180.0f);

	for(i = 0; i < 4; i++)
	{
		float dx = (i == 0 || i == 3) ? -w : w, dy = i < 2 ? -h : h;

		px[i] = x + dx*c - dy*s;
		py[i] = y + dx*s + dy*c;
	}
	DrawQuad(image, px, py);
}

/********************************************************/
/* Loading */

static int CreateTexture(struct texture_st *tex, int w, int h, const u32 *argb)
{
	D3DLOCKED_RECT	rect;
	int				tw = 1, th = 1, y = 0;

	while(tw < w)
		tw <<= 1;
	while(th < h)
		th <<= 1;

	if(!device || FAILED(IDirect3DDevice9_CreateTexture(device, tw, th, 1, 0, D3DFMT_A8R8G8B8, 
								D3DPOOL_MANAGED, &tex->data, NULL)))
	{
		Log("could not create a %dx%d texture", tw, th);
		tex->data = NULL;
		return 0;
	}

	if(FAILED(IDirect3DTexture9_LockRect(tex->data, 0, &rect, NULL, 0)))
	{
		IDirect3DTexture9_Release(tex->data);
		tex->data = NULL;
		return 0;
	}
	for(y = 0; y < th; y++)
	{
		u8 *line = (u8*)rect.pBits + y*rect.Pitch;

		memset(line, 0, tw*4);
		if(y < h)
			memcpy(line, argb + y*w, w*4);
	}
	IDirect3DTexture9_UnlockRect(tex->data, 0);

	tex->w = w;
	tex->h = h;
	tex->uscale = (float)w/tw;
	tex->vscale = (float)h/th;
	return 1;
}

static struct texture_st *LoadTexture(int id)
{
	struct texture_st	*tex = NULL;
	HRSRC				res = NULL;
	HGLOBAL				mem = NULL;
	u32					*data = NULL;
	int					w = 0, h = 0;

	if(id < FIRST_TEXTURE || id >= FIRST_TEXTURE + NUM_TEXTURES)
		return NULL;

	tex = &textures[id - FIRST_TEXTURE];
	if(tex->data)
		return tex;

	res = FindResourceA(NULL, MAKEINTRESOURCEA(id), (LPCSTR)RT_RCDATA);
	if(res)
		mem = LoadResource(NULL, res);
	if(mem)
		data = DecodePNG((const u8*)LockResource(mem), SizeofResource(NULL, res), &w, &h);
	if(!data)
	{
		Log("could not load image %d", id);
		return NULL;
	}

	if(!CreateTexture(tex, w, h, data))
		tex = NULL;
	free(data);
	return tex;
}

static ImagePtr NewImage(struct texture_st *tex)
{
	ImagePtr image = NULL;

	if(!tex)
		return NULL;

	image = (ImagePtr)malloc(sizeof(struct image_st));
	if(!image)
		return NULL;
	memset(image, 0, sizeof(struct image_st));

	image->tex = tex;
	image->r = 0xff;
	image->g = 0xff;
	image->b = 0xff;
	image->alpha = 0xff;
	image->tw = tex->w;
	image->th = tex->h;
	image->u2 = 1.0f;
	image->v2 = 1.0f;
	image->w = image->tw;
	image->h = image->th;
	return image;
}

ImagePtr LoadImage(int texture, int maptoscreen)
{
	ImagePtr image = NewImage(LoadTexture(texture));

	if(image && maptoscreen)
		MapToScreen(image);
	return image;
}

ImagePtr CreateImage(int width, int height, const u32 *argb)
{
	struct texture_st	*tex = NULL;
	ImagePtr			image = NULL;

	tex = (struct texture_st*)malloc(sizeof(struct texture_st));
	if(!tex)
		return NULL;

	memset(tex, 0, sizeof(struct texture_st));
	tex->owned = 1;
	if(CreateTexture(tex, width, height, argb))
		image = NewImage(tex);
	if(!image)
	{
		if(tex->data)
			IDirect3DTexture9_Release(tex->data);
		free(tex);
	}
	return image;
}

void FreeImage(ImagePtr *image)
{
	if(!(*image))
		return;

	if((*image)->tex->owned)
	{
		if((*image)->tex->data == quadTexture)
			FlushImages();
		IDirect3DTexture9_Release((*image)->tex->data);
		free((*image)->tex);
	}
	free(*image);
	*image = NULL;
}

/********************************************************/

void MapToScreen(ImagePtr image)
{
	if(!image)
		return;

	if(image->w < dW && image->w != 8)
		CalculateUV(0, 0, 320, 240, image);
	else
		CalculateUV(0, 0, dW, dH, image);
}

void CalculateUV(float posx, float posy, float width, float height, ImagePtr image)
{
	if(!image)
		return;

	// These just keep the numbers clean
	if(posx > image->tw)
		posx = posx - image->tw;
	if(posx < -1*image->tw)
		posx = posx + image->tw;

	if(posy > image->th)
		posy = posy - image->th;
	if(posy < -1*image->th)
		posy = posy + image->th;

	image->w = width;
	image->h = height;
	image->u1 = posx/image->tw;
	image->v1 = posy/image->th;
	image->u2 = (posx + width)/image->tw;
	image->v2 = (posy + height)/image->th;
}

void FlipH(ImagePtr image, u16 flip)
{
	if(!image)
		return;

	if((!image->FH && flip) || (image->FH && !flip))
	{
		float u1;

		u1 = image->u1;
		image->u1 = image->u2;
		image->u2 = u1;

		image->FH = !image->FH;
	}
}

void FlipV(ImagePtr image, u16 flip)
{
	if(!image)
		return;

	if((!image->FV && flip) || (image->FV && !flip))
	{
		float v1;

		v1 = image->v1;
		image->v1 = image->v2;
		image->v2 = v1;

		image->FV = !image->FV;
	}
}

void FlipHV(ImagePtr image, u16 flip)
{
	FlipH(image, flip);
	FlipV(image, flip);
}

void SetTextureColor(ImagePtr tex, u8 r, u8 g, u8 b)
{
	tex->r = r;
	tex->g = g;
	tex->b = b;
}

/********************************************************/
/* Scanlines, drawn over the screen in the scaled modes */

#define SCANSTEP 0x03

static u8 scanlineAlpha = 0x00;
static u8 scanlineEven = 1;

void DrawScanlines(int x, int y, int w, int lines, int scale)
{
	const int	dark = scale/2;		// of the lines each pattern line takes
	int			i = 0;

	if(!scanlineAlpha || !dark)
		return;

	for(i = 0; i < lines; i++)
	{
		const float top = y + i*scale + (scanlineEven ? scale - dark : 0);
		const float	px[4] = { x, x + w, x + w, x }, py[4] = { top, top, top + dark, top + dark };
		struct texture_st *white = LoadTexture(WHITEIMG);

		if(!white)
			return;
		AddQuad(white->data, px, py, 0, 0, 1, 1, D3DCOLOR_ARGB(scanlineAlpha, 0, 0, 0));
	}
	FlushImages();
}

void ToggleScanlineEvenOdd()
{
	scanlineEven = !scanlineEven;
}

void RaiseScanlineIntensity()
{
	if((int)scanlineAlpha + SCANSTEP > 0xff)
		scanlineAlpha = 0xff;
	else
		scanlineAlpha += SCANSTEP;
}

void LowerScanlineIntensity()
{
	if((int)scanlineAlpha - SCANSTEP < 0x00)
		scanlineAlpha = 0x00;
	else
		scanlineAlpha -= SCANSTEP;
}

int ScanlinesEven()
{
	return scanlineEven;
}

u8 GetScanlineIntensity()
{
	return scanlineAlpha*100/0xff;
}

u8 GetRawScanlineValue()
{
	return scanlineAlpha;
}

void SetRawScanlineIntensity(u8 intensity)
{
	scanlineAlpha = intensity;
}

void SetScanlinesEvenOrOdd(u8 Even)
{
	scanlineEven = Even != 0;
}
