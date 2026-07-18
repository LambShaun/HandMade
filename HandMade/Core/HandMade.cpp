#include<Windows.h>
#include<stdint.h>

#define internal static
#define local_persist static 
#define global_variable static 

typedef uint8_t uint8;
typedef uint16_t uint16;
typedef uint32_t uint32;
typedef uint64_t uint64;

typedef int8_t  int8;
typedef int16_t int16;
typedef int32_t int32;
typedef int64_t int64;

// TOODO(Shaun): This is global for now.
global_variable bool Running; //default initalized to zero
global_variable BITMAPINFO BitmapInfo;
global_variable void* BitmapMemory;
global_variable int BitmapWidth;
global_variable int BitmapHeight;
global_variable int BytesPerPixel = 4;

//  amazing Render
internal void
RenderWeirGradinet(int XOffset, int YOffset)
{
	int Width = BitmapWidth;
	int Height = BitmapHeight;

	int Pitch = Width * BytesPerPixel;
	uint8* ROW = (uint8*)BitmapMemory;
	for (int Y = 0; Y < BitmapHeight; ++Y)
	{
		uint32* Pixel = (uint32*)ROW;
		for (int X = 0; X < BitmapWidth; ++X)
		{
			// Pixel in memory : BB GG RR XX
			uint8 BLUE = (X + XOffset);
			uint8 GREEN= (Y + YOffset);
			
			/*
			Memory BB GG RR xx
			Register xx RR  GG BB
			Pixel  (32bits)
			*/
			
			*Pixel++ = ((GREEN<<8)|BLUE);
		}
		ROW += Pitch;
	}
}

// dib : Device indepenent bitmat
internal void Win32ResizeDIBSection(int Width, int Height)
{
	if (BitmapMemory)
	{
		VirtualFree(BitmapMemory, 0, MEM_RELEASE);
	}
	// TOODO(Shaun): Bulletproof this.
	// Mabybe don't free frist, free after, then free frist if than fails.

	// TOODO(Shaun): Free our DIBSection

	BitmapWidth = Width;
	BitmapHeight = Height;

	BitmapInfo.bmiHeader.biSize = sizeof(BitmapInfo.bmiHeader);
	BitmapInfo.bmiHeader.biWidth = BitmapWidth;
	BitmapInfo.bmiHeader.biHeight = -BitmapHeight;
	BitmapInfo.bmiHeader.biPlanes = 1;
	BitmapInfo.bmiHeader.biBitCount = 32; // rgb 8 8 8 dword aligned 
	BitmapInfo.bmiHeader.biCompression = BI_RGB;

	int BytesPerPixel = 4;
	int BitmapMemorySize = (Width*Height)* BytesPerPixel;

	BitmapMemory = VirtualAlloc(0,BitmapMemorySize,MEM_COMMIT,PAGE_READWRITE);

}
internal void Win32UpdateWindow(HDC DeviceContext, RECT ClientRect,int X, int Y, int Width, int Height)
{
	int WindowWidth = ClientRect.right - ClientRect.left;
	int WindowHeight = ClientRect.bottom - ClientRect.top;

	StretchDIBits(DeviceContext,
		0,0,BitmapWidth,BitmapHeight,
		0,0,WindowWidth,WindowHeight,
		BitmapMemory,&BitmapInfo,
		DIB_RGB_COLORS,SRCCOPY);
}

LRESULT Win32MainWindowCallBack(
	HWND Window,
	UINT Message,
	WPARAM wParam,
	LPARAM lParam
)
{
	LRESULT Result = 0;
	switch (Message)
	{
		case WM_SIZE:
		{
			RECT ClientRect;
			GetClientRect(Window,&ClientRect);
			int Width = ClientRect.right - ClientRect.left;
			int Height = ClientRect.bottom - ClientRect.top;
			Win32ResizeDIBSection(Width,Height);
			OutputDebugStringA("WM_SIZE\n");
		} break;
		
		case WM_CLOSE:
		{
			// TOODO(Shaun): Handle this with a message to the user? (like dou you really want to close)
			Running = false;
		} break;
		
		case WM_ACTIVATEAPP:
		{
			OutputDebugStringA("WM_ACTIVATEAPP\n");
		} break;

		case WM_DESTROY:
		{
			// TOODO(Shaun): Handle this as an error - recreate window?
			Running = false;
		} break;

		case WM_PAINT:
		{
			PAINTSTRUCT Paint;
			HDC DeviceContext = BeginPaint(Window, &Paint);
			int X = Paint.rcPaint.left;
			int Y = Paint.rcPaint.top;
			int Height = Paint.rcPaint.bottom - Paint.rcPaint.top;
			int Width = Paint.rcPaint.right - Paint.rcPaint.left;

			RECT ClientRect;
			GetClientRect(Window, &ClientRect);
			
			Win32UpdateWindow(DeviceContext, ClientRect,X,Y,Width,Height);
			EndPaint(Window,&Paint);	
		}break;

		default:
		{
			// OutputDebugStringA("default\n");
			Result = DefWindowProc(Window,Message,wParam, lParam);
		} break;
	}
	return (Result);
}

int WINAPI 
WinMain(HINSTANCE Instance,
	HINSTANCE PrevInstance,
	LPSTR     CommandLine,
	int       ShowCmd)
{
	WNDCLASS WindowClass = {};

	// TOODO(Shaun): Check if HREDRAW|VREDRAW|OWNDC still matter;
	WindowClass.style = CS_HREDRAW|CS_VREDRAW;
	WindowClass.lpfnWndProc = Win32MainWindowCallBack;
	WindowClass.hInstance = Instance;
	// WindowClass.hIcon;
	WindowClass.lpszClassName = L"HandMadeHeroWindowClass";

	if (RegisterClass(&WindowClass))
	{
		HWND Window = 
			CreateWindowEx(
				0,
				WindowClass.lpszClassName,
				L"HandMadeHero",
				WS_OVERLAPPEDWINDOW|WS_VISIBLE,
				CW_USEDEFAULT,
				CW_USEDEFAULT,
				CW_USEDEFAULT,
				CW_USEDEFAULT,
				0,
				0,
				Instance,
				0);
		if (Window)
		{
			Running = true;
			int XOffset = 1210;
			int YOffset = 111;
			while(Running)
			{
				MSG Message;
				while (PeekMessage(&Message, 0, 0, 0, PM_REMOVE))
				{
					if (Message.message == WM_QUIT)
					{
						Running = false;
					}
					TranslateMessage(&Message);
					DispatchMessage(&Message);
				}
				RenderWeirGradinet(XOffset, YOffset);
				
				HDC DeviceContext =GetDC(Window) ;

				RECT ClientRect;
				GetClientRect(Window, &ClientRect);

				int WindowWidth = ClientRect.right - ClientRect.left;
				int WindowHeight = ClientRect.bottom - ClientRect.top;
				Win32UpdateWindow(DeviceContext,ClientRect, 0, 0, WindowWidth, WindowHeight);

				ReleaseDC(Window,DeviceContext);
				++XOffset;
			
			}	
		}
		else
		{
			//TOODO(Shuan): Logging
		}
	}
	else
	{
		//TOODO(Shaun): Logging
	}
	return (0);
}