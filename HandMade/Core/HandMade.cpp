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

struct Win32_offscreen_buffer
{
	BITMAPINFO Info;
	void* Memory;
	int Width;
	int Pitch;
	int Height;
	int BytesPerPixel;
};

// TOODO(Shaun): This is global for now.
global_variable bool GlobalRunning; //default initalized to zero
global_variable Win32_offscreen_buffer GlobalBackBuffer;


struct Win32_Window_Dimension
{
	int Width;
	int Height;
};

Win32_Window_Dimension
Win32GetWindowDimension(HWND Window)
{
	Win32_Window_Dimension Result;
	RECT ClientRect;
	GetClientRect(Window, &ClientRect);
	Result.Width = ClientRect.right - ClientRect.left;
	Result.Height = ClientRect.bottom - ClientRect.top;
	return Result;
} 

//  amazing Render
internal void
RenderWeirGradinet(Win32_offscreen_buffer Buffer, int XOffset, int YOffset)
{
	// TOODO(Shaun)  Let's see what the optimizer does
	uint8* ROW = (uint8*)Buffer.Memory;
	for (int Y = 0; Y < Buffer.Height; ++Y)
	{
		uint32* Pixel = (uint32*)ROW;
		for (int X = 0; X < Buffer.Width; ++X)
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
		ROW += Buffer.Pitch;
	}
}

// dib : Device indepenent bitmat
internal void 
Win32ResizeDIBSection(Win32_offscreen_buffer* Buffer, int Width, int Height)
{
	if (Buffer->Memory)
	{
		VirtualFree(Buffer->Memory, 0, MEM_RELEASE);
	}
	// TOODO(Shaun): Bulletproof this.
	// Mabybe don't free frist, free after, then free frist if than fails.

	Buffer->Width = Width;
	Buffer->Height = Height;
	Buffer->BytesPerPixel = 4;

	Buffer->Info.bmiHeader.biSize = sizeof(Buffer->Info.bmiHeader);
	Buffer->Info.bmiHeader.biWidth = Buffer->Width;
	Buffer->Info.bmiHeader.biHeight = - Buffer->Height;
	Buffer->Info.bmiHeader.biPlanes = 1;
	Buffer->Info.bmiHeader.biBitCount = 32; // rgb 8 8 8 dword aligned 
	Buffer->Info.bmiHeader.biCompression = BI_RGB;

	int BitmapMemorySize = (Width*Height)* Buffer->BytesPerPixel;

	Buffer->Memory = VirtualAlloc(0,BitmapMemorySize,MEM_COMMIT,PAGE_READWRITE);

	Buffer->Pitch = Width * Buffer->BytesPerPixel;

}
internal void 
Win32DisplayBufferInWindow(HDC DeviceContext, int WindowWidth,int WindowHeight ,Win32_offscreen_buffer* Buffer,int X, int Y, int Width, int Height)
{

	StretchDIBits(DeviceContext,
		0,0,WindowWidth,WindowHeight,
		0,0,Buffer->Width,Buffer->Height,
		Buffer->Memory,&Buffer->Info,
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
		} break;
		
		case WM_CLOSE:
		{
			// TOODO(Shaun): Handle this with a message to the user? (like dou you really want to close)
			GlobalRunning = false;
		} break;
		
		case WM_ACTIVATEAPP:
		{
			OutputDebugStringA("WM_ACTIVATEAPP\n");
		} break;

		case WM_DESTROY:
		{
			// TOODO(Shaun): Handle this as an error - recreate window?
			GlobalRunning = false;
		} break;

		case WM_PAINT:
		{
			PAINTSTRUCT Paint;
			HDC DeviceContext = BeginPaint(Window, &Paint);
			int X = Paint.rcPaint.left;
			int Y = Paint.rcPaint.top;
			int Height = Paint.rcPaint.bottom - Paint.rcPaint.top;
			int Width = Paint.rcPaint.right - Paint.rcPaint.left;

			Win32_Window_Dimension Dimension = Win32GetWindowDimension(Window);
			
			Win32DisplayBufferInWindow(DeviceContext,Dimension.Width,Dimension.Height,&GlobalBackBuffer,X,Y,Width,Height);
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

	// uint8 olebigmemory[985 * 1024] ={};
	WNDCLASS WindowClass = {};

	Win32ResizeDIBSection(&GlobalBackBuffer, 1920,1080);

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
			int XOffset = 0;
			int YOffset = 0;
			
			GlobalRunning = true;

			while(GlobalRunning)
			{
				MSG Message;
				while (PeekMessage(&Message, 0, 0, 0, PM_REMOVE))
				{
					if (Message.message == WM_QUIT)
					{
						GlobalRunning = false;
					}
					TranslateMessage(&Message);
					DispatchMessage(&Message);
				}
				RenderWeirGradinet(GlobalBackBuffer,XOffset, YOffset);
				
				HDC DeviceContext =GetDC(Window) ;

				Win32_Window_Dimension Dimension = Win32GetWindowDimension(Window);
				
				Win32DisplayBufferInWindow(DeviceContext,Dimension.Width,Dimension.Height, &GlobalBackBuffer,0, 0,Dimension.Width, Dimension.Height);

				ReleaseDC(Window,DeviceContext);
				++XOffset;
				YOffset +=2;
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