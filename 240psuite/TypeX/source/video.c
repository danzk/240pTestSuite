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
 * Everything is drawn to a texture with the size of the pattern (320x240 for 
 * the scaled modes) and that is copied to the screen in whole multiples with
 * no filtering, so a 240p pattern stays a 240p pattern on a 31khz monitor.
 *
 * Only fixed function Direct3D 9 is used, as the older boards have Direct3D 8 
 * class cards, and nothing newer than what comes with Windows XP SP2.
 */

#define COBJMACROS
#include "video.h"
#include "image.h"
#include "controller.h"
#include "menu.h"
#include "options.h"
#include "png.h"
#include "sound.h"
#include <d3d9.h>
#include <math.h>

#define MAX_PANEL_MODES	32
#define MAX_STAT_FRAMES	1024

int vmode	= VIDEO_480P_SL;
int dW		= 320;
int dH		= 240;

static HWND					hwnd = NULL;
static IDirect3D9			*d3d = NULL;
static IDirect3DDevice9		*device = NULL;
static IDirect3DTexture9	*sceneTex = NULL;
static IDirect3DSurface9	*sceneSurf = NULL;
static IDirect3DQuery9		*query = NULL;
static D3DADAPTER_IDENTIFIER9 adapter;
static D3DCAPS9				caps;
static D3DPRESENT_PARAMETERS pp;

static int	windowed = 0, inScene = 0, view = VIEW_MENU, screenshot = 0;
static int	pW = 320, pH = 240;			// pattern size
static int	texW = 512, texH = 256;		// scene texture size

static DisplayMode	panelModes[MAX_PANEL_MODES];
static DisplayMode	mode240 = { 320, 240, 60 }, mode480 = { 640, 480, 60 };
static int	numPanelModes = 0, panelMode = 0, has240 = 0;

static double	lastFrame = 0, frameTimes[MAX_STAT_FRAMES];
static int		numFrames = 0, lateFrames = 0;

/********************************************************/
/* Window */

static LRESULT CALLBACK WndProc(HWND wnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	switch(msg)
	{
		case WM_CLOSE:
			EndProgram = 1;
			return 0;
		case WM_KEYDOWN:
		case WM_SYSKEYDOWN:
			if(wparam == VK_F4 && msg == WM_SYSKEYDOWN)
				break;
			if(!(lparam & (1 << 30)))	// not a repeat
			{
				if(wparam == VK_F12)
					TakeScreenshot();
				KeyboardEvent((int)wparam, 1);
			}
			return 0;
		case WM_KEYUP:
		case WM_SYSKEYUP:
			KeyboardEvent((int)wparam, 0);
			return 0;
		case WM_KILLFOCUS:
			KeyboardEvent(0, 0);
			break;
		case WM_SETCURSOR:
			if(windowed)
				break;
			SetCursor(NULL);
			return TRUE;
		case WM_SYSCOMMAND:		// no screen saver or power saving during a test
			if((wparam & 0xFFF0) == SC_SCREENSAVE || (wparam & 0xFFF0) == SC_MONITORPOWER)
				return 0;
			break;
	}
	return DefWindowProcA(wnd, msg, wparam, lparam);
}

static void PumpMessages()
{
	MSG msg;

	while(PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE))
	{
		if(msg.message == WM_QUIT)
			EndProgram = 1;
		TranslateMessage(&msg);
		DispatchMessageA(&msg);
	}
}

static int OpenWindow()
{
	WNDCLASSA	wc;
	DWORD		style = windowed ? WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX : WS_POPUP;

	memset(&wc, 0, sizeof(wc));
	wc.lpfnWndProc = WndProc;
	wc.hInstance = GetModuleHandleA(NULL);
	wc.hCursor = LoadCursorA(NULL, (LPCSTR)IDC_ARROW);
	wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
	wc.lpszClassName = "240pTestSuite";
	RegisterClassA(&wc);

	hwnd = CreateWindowExA(windowed ? 0 : WS_EX_TOPMOST, wc.lpszClassName, "240p Test Suite", style,
				windowed ? CW_USEDEFAULT : 0, 0, 640, 480, NULL, NULL, wc.hInstance, NULL);
	if(!hwnd)
		return 0;

	// The first ShowWindow follows what the shell or a script asked for
	ShowWindow(hwnd, windowed ? SW_SHOWDEFAULT : SW_SHOW);
	if(!windowed)
		SetForegroundWindow(hwnd);
	return 1;
}

static void SizeWindow(int w, int h)
{
	RECT r = { 0, 0, 0, 0 };

	r.right = w;
	r.bottom = h;
	AdjustWindowRect(&r, GetWindowLongA(hwnd, GWL_STYLE), FALSE);
	SetWindowPos(hwnd, NULL, 0, 0, r.right - r.left, r.bottom - r.top, 
				SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

/********************************************************/
/* Display modes */

// 60hz is what arcade monitors and the tests expect
static int BetterRate(int hz, int old)
{
	return abs(hz - 60) < abs(old - 60);
}

static void ListModes()
{
	UINT i = 0, count = 0;

	has240 = numPanelModes = 0;
	mode240.hz = mode480.hz = 0;

	count = IDirect3D9_GetAdapterModeCount(d3d, D3DADAPTER_DEFAULT, D3DFMT_X8R8G8B8);
	for(i = 0; i < count; i++)
	{
		D3DDISPLAYMODE	m;
		int				j = 0, w = 0, h = 0, hz = 0;

		if(FAILED(IDirect3D9_EnumAdapterModes(d3d, D3DADAPTER_DEFAULT, D3DFMT_X8R8G8B8, i, &m)))
			continue;

		w = m.Width;
		h = m.Height;
		hz = m.RefreshRate;

		if(w == 320 && h == 240)
		{
			if(!has240 || BetterRate(hz, mode240.hz))
				mode240.hz = hz;
			has240 = 1;
			continue;
		}
		if(w == 640 && h == 480)
		{
			if(!mode480.hz || BetterRate(hz, mode480.hz))
				mode480.hz = hz;
			continue;
		}
		if(w < 640 || h < 480 || w > (int)caps.MaxTextureWidth || h > (int)caps.MaxTextureHeight || abs(hz - 60) > 3)
			continue;

		for(j = 0; j < numPanelModes; j++)
			if(panelModes[j].w == w && panelModes[j].h == h)
				break;
		if(j == MAX_PANEL_MODES)
			continue;
		if(j == numPanelModes)
		{
			panelModes[j].w = w;
			panelModes[j].h = h;
			panelModes[j].hz = hz;
			numPanelModes ++;
		}
		else if(BetterRate(hz, panelModes[j].hz))
			panelModes[j].hz = hz;
	}

	if(windowed)	// nothing is really switched, so allow it
		has240 = 1;
	if(!mode240.hz)
		mode240.hz = 60;
	if(!mode480.hz)
		mode480.hz = 60;

	Log("modes: 320x240 %s, 640x480@%d, %d others", has240 ? "yes" : "no", mode480.hz, numPanelModes);
	for(i = 0; i < (UINT)numPanelModes; i++)
		Log("  %dx%d@%d", panelModes[i].w, panelModes[i].h, panelModes[i].hz);
}

int GetNumPanelModes()
{
	return numPanelModes;
}

int GetPanelMode()
{
	return panelMode;
}

DisplayMode GetPanelModeData(int index)
{
	DisplayMode none = { 0, 0, 0 };

	return index >= 0 && index < numPanelModes ? panelModes[index] : none;
}

void *GetWindowHandle()
{
	return hwnd;
}

int VideoModeAvailable(int mode)
{
	if(mode == VIDEO_240P)
		return has240;
	if(mode == VIDEO_PANEL || mode == VIDEO_PANEL_SL)
		return numPanelModes > 0;
	return 1;
}

DisplayMode GetDisplayFor(int mode)
{
	if(mode == VIDEO_240P)
		return mode240;
	if((mode == VIDEO_PANEL || mode == VIDEO_PANEL_SL) && numPanelModes)
		return panelModes[panelMode];
	return mode480;
}

void GetVideoModeStr(char *res, int shortdesc)
{
	DisplayMode	m = GetDisplayFor(vmode);

	switch(vmode)
	{
		case VIDEO_240P:
			strcpy(res, shortdesc ? "[240p]" : "320x240p");
			break;
		case VIDEO_480P_SL:
			strcpy(res, shortdesc ? "[480p LD]" : "640x480p (scaled 240p)");
			break;
		case VIDEO_480P:
			strcpy(res, shortdesc ? "[480p 1:1]" : "640x480p (Scaling disabled)");
			break;
		case VIDEO_PANEL_SL:
			sprintf(res, shortdesc ? "[%dx%d LD]" : "%dx%dp (scaled 240p)", m.w, m.h);
			break;
		case VIDEO_PANEL:
			sprintf(res, shortdesc ? "[%dx%d 1:1]" : "%dx%dp (Scaling disabled)", m.w, m.h);
			break;
	}
}

/********************************************************/
/* Device */

static int TextureSize(int size)
{
	int t = 1;

	while(t < size)
		t <<= 1;
	return t;
}

static void ReleaseSceneData()
{
	if(query)
		IDirect3DQuery9_Release(query);
	if(sceneSurf)
		IDirect3DSurface9_Release(sceneSurf);
	if(sceneTex)
		IDirect3DTexture9_Release(sceneTex);
	query = NULL;
	sceneSurf = NULL;
	sceneTex = NULL;
}

static int CreateSceneData()
{
	HRESULT	hr = 0;

	texW = TextureSize(pW);
	texH = TextureSize(pH);
	hr = IDirect3DDevice9_CreateTexture(device, texW, texH, 1, D3DUSAGE_RENDERTARGET, 
					D3DFMT_X8R8G8B8, D3DPOOL_DEFAULT, &sceneTex, NULL);
	if(SUCCEEDED(hr))
		hr = IDirect3DTexture9_GetSurfaceLevel(sceneTex, 0, &sceneSurf);
	if(FAILED(hr))
	{
		Log("scene texture %dx%d failed: %08lx", texW, texH, hr);
		ReleaseSceneData();
		return 0;
	}

	// Without this the driver can queue frames ahead, which adds lag
	if(FAILED(IDirect3DDevice9_CreateQuery(device, D3DQUERYTYPE_EVENT, &query)))
	{
		Log("no event queries, frames can not be kept in step");
		query = NULL;
	}

	if(!windowed)	// patterns must not go through the desktop's gamma settings
	{
		D3DGAMMARAMP	ramp;
		int				i = 0;

		for(i = 0; i < 256; i++)
			ramp.red[i] = ramp.green[i] = ramp.blue[i] = i*257;
		IDirect3DDevice9_SetGammaRamp(device, 0, D3DSGR_NO_CALIBRATION, &ramp);
	}
	return 1;
}

static void FillPresentParameters(int mode)
{
	DisplayMode	m = GetDisplayFor(mode);

	memset(&pp, 0, sizeof(pp));
	pp.BackBufferWidth = m.w;
	pp.BackBufferHeight = m.h;
	pp.BackBufferFormat = D3DFMT_X8R8G8B8;
	pp.BackBufferCount = 1;
	pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
	pp.hDeviceWindow = hwnd;
	pp.Windowed = windowed;
	pp.FullScreen_RefreshRateInHz = windowed ? 0 : m.hz;
	pp.PresentationInterval = D3DPRESENT_INTERVAL_ONE;
}

static void SetPatternSize(int mode)
{
	DisplayMode	m = GetDisplayFor(mode);

	pW = 320;
	pH = 240;
	if(mode == VIDEO_480P || mode == VIDEO_PANEL)
	{
		pW = m.w;
		pH = m.h;
	}
}

static int OutputScale()
{
	int x = pp.BackBufferWidth / pW, y = pp.BackBufferHeight / pH;

	return x < y ? x : y;
}

static int ApplyMode(int mode)
{
	HRESULT	hr = 0;

	ReleaseSceneData();
	SetPatternSize(mode);
	FillPresentParameters(mode);
	if(windowed)
		SizeWindow(pp.BackBufferWidth, pp.BackBufferHeight);

	hr = IDirect3DDevice9_Reset(device, &pp);
	if(FAILED(hr))
	{
		Log("%ux%u@%u refused: %08lx", pp.BackBufferWidth, pp.BackBufferHeight, pp.FullScreen_RefreshRateInHz, hr);
		return 0;
	}
	return CreateSceneData();
}

int SetPanelVideoMode(int mode, int panel)
{
	int	oldMode = vmode, oldPanel = panelMode, ok = 1;

	if(mode < 0 || mode >= TOTAL_VMODES || !VideoModeAvailable(mode) || 
		panel < 0 || (panel && panel >= numPanelModes))
		return 0;
	if(mode == oldMode && panel == oldPanel)
		return 1;

	SoundQuiet();
	vmode = mode;
	panelMode = panel;
	if(!ApplyMode(vmode))
	{
		ok = 0;
		vmode = oldMode;
		panelMode = oldPanel;
		if(!ApplyMode(vmode))
		{
			Log("could not go back to the previous mode, closing");
			EndProgram = 1;
		}
	}

	SetView(view);
	ResetFrameStats();
	return ok;
}

int SetVideoMode(int mode)
{
	return SetPanelVideoMode(mode, panelMode);
}

int InitVideo(int useWindow)
{
	typedef IDirect3D9 *(WINAPI *CREATEFUNC)(UINT);
	HMODULE		lib = NULL;
	CREATEFUNC	create = NULL;
	HRESULT		hr = 0;

	windowed = useWindow;
	if(!OpenWindow())
		return 0;

	lib = LoadLibraryA("d3d9.dll");
	if(lib)
		create = (CREATEFUNC)(void*)GetProcAddress(lib, "Direct3DCreate9");
	if(create)
		d3d = create(D3D_SDK_VERSION);
	if(!d3d)
	{
		Log("Direct3D 9 is not available");
		return 0;
	}

	IDirect3D9_GetAdapterIdentifier(d3d, D3DADAPTER_DEFAULT, 0, &adapter);
	hr = IDirect3D9_GetDeviceCaps(d3d, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, &caps);
	Log("%s [%04lx:%04lx], %s", adapter.Description, adapter.VendorId, adapter.DeviceId, adapter.Driver);
	if(FAILED(hr))
	{
		Log("the display driver has no Direct3D 9 support: %08lx", hr);
		return 0;
	}

	ListModes();
	SetPatternSize(vmode);
	FillPresentParameters(vmode);
	if(windowed)
		SizeWindow(pp.BackBufferWidth, pp.BackBufferHeight);

	// Without FPU_PRESERVE Direct3D leaves the FPU in single precision, 
	// which is not enough for the performance counter
	hr = IDirect3D9_CreateDevice(d3d, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hwnd, 
				D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE, &pp, &device);
	if(FAILED(hr))
	{
		Log("Direct3D 9 device failed: %08lx", hr);
		device = NULL;
		return 0;
	}
	if(!CreateSceneData())
		return 0;

	InitImages(device);
	SetView(VIEW_MENU);
	ResetFrameStats();
	SetThreadExecutionState(ES_CONTINUOUS | ES_DISPLAY_REQUIRED);
	return 1;
}

void EndVideo()
{
	EndImages();
	ReleaseSceneData();
	if(device)
		IDirect3DDevice9_Release(device);
	if(d3d)
		IDirect3D9_Release(d3d);
	if(hwnd)
		DestroyWindow(hwnd);
	device = NULL;
	d3d = NULL;
	hwnd = NULL;
}

// Another program can take the screen away from us, wait and get it back
static int DeviceReady()
{
	while(!EndProgram)
	{
		HRESULT hr = IDirect3DDevice9_TestCooperativeLevel(device);

		if(hr == D3D_OK)
		{
			if(sceneSurf)
				return 1;
			hr = D3DERR_DEVICENOTRESET;
		}
		if(hr == D3DERR_DEVICENOTRESET)
		{
			if(ApplyMode(vmode))
			{
				ResetFrameStats();
				return 1;
			}
		}
		else if(hr != D3DERR_DEVICELOST)
		{
			Log("Direct3D 9 device error: %08lx", hr);
			EndProgram = 1;
		}
		Sleep(50);
		PumpMessages();
	}
	return 0;
}

/********************************************************/
/* Frames */

int SetView(int newview)
{
	int old = view;

	view = newview;
	if(view == VIEW_MENU)
	{
		int x = pW/320, y = pH/240, scale = x < y ? x : y;

		dW = 320;
		dH = 240;
		SetDrawView((pW - 320*scale)/2, (pH - 240*scale)/2, scale);
	}
	else
	{
		dW = pW;
		dH = pH;
		SetDrawView(0, 0, 1);
	}
	return old;
}

static void SetStates(int blend)
{
	IDirect3DDevice9_SetRenderState(device, D3DRS_ZENABLE, D3DZB_FALSE);
	IDirect3DDevice9_SetRenderState(device, D3DRS_LIGHTING, FALSE);
	IDirect3DDevice9_SetRenderState(device, D3DRS_CULLMODE, D3DCULL_NONE);
	IDirect3DDevice9_SetRenderState(device, D3DRS_DITHERENABLE, FALSE);
	IDirect3DDevice9_SetRenderState(device, D3DRS_ALPHABLENDENABLE, blend);
	IDirect3DDevice9_SetRenderState(device, D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
	IDirect3DDevice9_SetRenderState(device, D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	IDirect3DDevice9_SetTextureStageState(device, 0, D3DTSS_COLOROP, D3DTOP_MODULATE);
	IDirect3DDevice9_SetTextureStageState(device, 0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
	IDirect3DDevice9_SetTextureStageState(device, 0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
	IDirect3DDevice9_SetTextureStageState(device, 0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
	IDirect3DDevice9_SetTextureStageState(device, 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
	IDirect3DDevice9_SetTextureStageState(device, 0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
	IDirect3DDevice9_SetTextureStageState(device, 1, D3DTSS_COLOROP, D3DTOP_DISABLE);
	IDirect3DDevice9_SetSamplerState(device, 0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
	IDirect3DDevice9_SetSamplerState(device, 0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
	IDirect3DDevice9_SetSamplerState(device, 0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
	IDirect3DDevice9_SetSamplerState(device, 0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
	IDirect3DDevice9_SetSamplerState(device, 0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
}

void StartScene()
{
	PumpMessages();
	inScene = 0;
	if(EndProgram || !DeviceReady())
		return;

	IDirect3DDevice9_SetRenderTarget(device, 0, sceneSurf);
	IDirect3DDevice9_Clear(device, 0, NULL, D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
	if(FAILED(IDirect3DDevice9_BeginScene(device)))
		return;
	SetStates(TRUE);
	inScene = 1;
}

// Returns the pixels of a render target, to be freed by the caller
static u32 *ReadSurface(IDirect3DSurface9 *surf, int w, int h)
{
	IDirect3DSurface9	*copy = NULL;
	D3DSURFACE_DESC		desc;
	D3DLOCKED_RECT		rect;
	u32					*data = NULL;
	int					y = 0;

	IDirect3DSurface9_GetDesc(surf, &desc);
	if(FAILED(IDirect3DDevice9_CreateOffscreenPlainSurface(device, desc.Width, desc.Height, desc.Format, 
							D3DPOOL_SYSTEMMEM, &copy, NULL)))
		return NULL;

	if(SUCCEEDED(IDirect3DDevice9_GetRenderTargetData(device, surf, copy)) &&
		SUCCEEDED(IDirect3DSurface9_LockRect(copy, &rect, NULL, D3DLOCK_READONLY)))
	{
		data = (u32*)malloc(w*h*sizeof(u32));
		for(y = 0; data && y < h; y++)
			memcpy(data + y*w, (u8*)rect.pBits + y*rect.Pitch, w*sizeof(u32));
		IDirect3DSurface9_UnlockRect(copy);
	}
	IDirect3DSurface9_Release(copy);
	return data;
}

ImagePtr CopyFrameBufferToImage()
{
	ImagePtr	image = NULL;
	u32			*data = NULL;
	int			i = 0;

	if(!device || !sceneSurf)
		return NULL;

	data = ReadSurface(sceneSurf, pW, pH);
	if(!data)
		return NULL;

	for(i = 0; i < pW*pH; i++)
		data[i] |= 0xff000000;
	image = CreateImage(pW, pH, data);
	free(data);
	if(image)
		image->wholeScreen = 1;
	return image;
}

void TakeScreenshot()
{
	screenshot = 1;
}

static void SaveScreenshot(IDirect3DSurface9 *surf)
{
	static int	count = 0;
	char		name[32];
	u32			*data = NULL;

	screenshot = 0;
	do
		sprintf(name, "shot%03d.png", ++count);
	while(count < 999 && GetFileAttributesA(ProgramFile(name)) != INVALID_FILE_ATTRIBUTES);

	data = ReadSurface(surf, pp.BackBufferWidth, pp.BackBufferHeight);
	if(!data || !SavePNG(ProgramFile(name), data, pp.BackBufferWidth, pp.BackBufferHeight))
		Log("could not save %s", name);
	free(data);
}

static void ShowFrame()
{
	IDirect3DSurface9	*back = NULL;
	int					scale = OutputScale(), x = 0, y = 0;
	double				now = 0;

	if(FAILED(IDirect3DDevice9_GetBackBuffer(device, 0, 0, D3DBACKBUFFER_TYPE_MONO, &back)))
		return;

	x = ((int)pp.BackBufferWidth - pW*scale)/2;
	y = ((int)pp.BackBufferHeight - pH*scale)/2;

	IDirect3DDevice9_SetRenderTarget(device, 0, back);
	IDirect3DDevice9_Clear(device, 0, NULL, D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
	if(SUCCEEDED(IDirect3DDevice9_BeginScene(device)))
	{
		SetStates(FALSE);
		DrawTextureQuad(sceneTex, x, y, pW*scale, pH*scale, (float)pW/texW, (float)pH/texH, 0xffffffff);
		if(ScaledMode())
		{
			SetStates(TRUE);
			DrawScanlines(x, y, pW*scale, pH, scale);
		}
		IDirect3DDevice9_SetTexture(device, 0, NULL);
		IDirect3DDevice9_EndScene(device);
	}
	if(screenshot)
		SaveScreenshot(back);
	IDirect3DSurface9_Release(back);

	IDirect3DDevice9_Present(device, NULL, NULL, NULL, NULL);

	now = Now();
	if(query && SUCCEEDED(IDirect3DQuery9_Issue(query, D3DISSUE_END)))
	{
		// Bounded, in case a driver never answers
		while(IDirect3DQuery9_GetData(query, NULL, 0, D3DGETDATA_FLUSH) == S_FALSE && Now() - now < 0.2)
			Sleep(0);
	}

	now = Now();
	if(lastFrame)
	{
		double took = now - lastFrame;

		frameTimes[numFrames % MAX_STAT_FRAMES] = took;
		numFrames ++;
		if(numFrames > 30 && took > 1.5*FrameTime())
			lateFrames ++;
	}
	lastFrame = now;
	SoundUpdate();
}

void EndScene()
{
	if(!inScene)
	{
		DrawMenu = 0;
		return;
	}

	FlushImages();
	IDirect3DDevice9_EndScene(device);
	inScene = 0;

	if(!DrawMenu)
		ShowFrame();
	else
	{
		DrawMenu = 0;
		ShowMenu();
	}
}

/********************************************************/
/* Timing */

void ResetFrameStats()
{
	numFrames = lateFrames = 0;
	lastFrame = 0;
}

static int CompareDoubles(const void *a, const void *b)
{
	double x = *(const double*)a, y = *(const double*)b;

	return x < y ? -1 : x > y;
}

// Counts whole refreshes in the time all the frames took, so that late frames
// and the jitter of each one do not matter
static double MeasuredHz()
{
	static double	sorted[MAX_STAT_FRAMES];
	double			median = 0, sum = 0, refreshes = 0;
	int				i = 0, n = numFrames < MAX_STAT_FRAMES ? numFrames : MAX_STAT_FRAMES;

	if(n < 60)
		return 0;

	memcpy(sorted, frameTimes, n*sizeof(double));
	qsort(sorted, n, sizeof(double), CompareDoubles);
	median = sorted[n/2];
	if(median <= 0)
		return 0;

	for(i = 0; i < n; i++)
	{
		sum += sorted[i];
		refreshes += floor(sorted[i]/median + 0.5);
	}
	return refreshes/sum;
}

double FrameTime()
{
	int hz = GetDisplayFor(vmode).hz;

	return 1.0/(hz > 0 ? hz : 60);
}

double LastFrameShown()
{
	return lastFrame ? lastFrame : Now();
}

void GetVideoInfo(VideoInfo *info)
{
	D3DDISPLAYMODE	m;
	const DWORD		hi = adapter.DriverVersion.HighPart, lo = adapter.DriverVersion.LowPart;

	memset(info, 0, sizeof(*info));
	snprintf(info->adapter, sizeof(info->adapter), "%s", adapter.Description);
	snprintf(info->driver, sizeof(info->driver), "%.30s %lu.%lu.%lu.%lu", adapter.Driver, 
				hi >> 16, hi & 0xffff, lo >> 16, lo & 0xffff);
	if(SUCCEEDED(IDirect3DDevice9_GetDisplayMode(device, 0, &m)))
	{
		info->mode.w = m.Width;
		info->mode.h = m.Height;
		info->mode.hz = m.RefreshRate;
	}
	info->scale = OutputScale();
	info->hz = MeasuredHz();
	info->frames = numFrames;
	info->late = lateFrames;
	info->maxTexture = caps.MaxTextureWidth;
	info->windowed = windowed;
}
