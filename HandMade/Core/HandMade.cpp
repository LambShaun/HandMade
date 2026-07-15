#include<Windows.h>

#define internal static
#define local_persist static 
#define global_variable static 


// TOODO(Shaun): This is global for now.
global_variable bool Running; //default initalized to zero
global_variable BITMAPINFO BitmapInfo;
global_variable void* BitmapMemory;
global_variable HBITMAP BitmapHandle;
global_variable HDC BitmapDeviceContext;

// dib : Device indepenent bitmat
internal void Win32ResizeDIBSection(int Width,int Height)
{
	// TOODO(Shaun): Bulletproof this.
	// Mabybe don't free frist, free after, then free frist if than fails.

	// TOODO(Shaun): Free our DIBSection

	if (BitmapHandle)
	{
		DeleteObject(BitmapHandle);
	}
	if(!BitmapDeviceContext)
	{
		// TOODO(Shaun): Should we recreate these under certain special circumstances.
		BitmapDeviceContext = CreateCompatibleDC(0);
	}

	BITMAPINFO BitmapInfo;
	BitmapInfo.bmiHeader.biSize= sizeof(BitmapInfo.bmiHeader);
	BitmapInfo.bmiHeader.biWidth = Width;
	BitmapInfo.bmiHeader.biHeight = Height;
	BitmapInfo.bmiHeader.biPlanes = 1;
	BitmapInfo.bmiHeader.biBitCount = 32; // rgb 8 8 8 dword aligned 
	BitmapInfo.bmiHeader.biCompression = BI_RGB;

	// TOODO(Shaun): maybe we can just allocate this ourselves?

	BitmapHandle = CreateDIBSection(
		BitmapDeviceContext,&BitmapInfo,
		DIB_RGB_COLORS,
		&BitmapMemory,
		NULL,NULL);
	
}

internal void Win32UpdateWindow(HDC DeviceContext, int X, int Y, int Width, int Height)
{
	StretchDIBits(DeviceContext,
		X,Y,Width,Height, // window buffer
		X,Y,Width,Height, // drawing buffer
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

			Win32UpdateWindow(DeviceContext,X,Y,Width,Height);
			local_persist DWORD Operation = WHITENESS;
			PatBlt(DeviceContext,X,Y,Width,Height,Operation);
			if (Operation == WHITENESS)
			{
				Operation = BLACKNESS;
			}
			else
			{
				Operation = WHITENESS;
			}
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
	WindowClass.style = CS_OWNDC|CS_HREDRAW|CS_VREDRAW;
	WindowClass.lpfnWndProc = Win32MainWindowCallBack;
	WindowClass.hInstance = Instance;
	// WindowClass.hIcon;
	WindowClass.lpszClassName = L"HandMadeHeroWindowClass";

	if (RegisterClass(&WindowClass))
	{
		HWND WindowHandle = 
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
		if (WindowHandle)
		{
			Running = true;
			while(Running)
			{
				MSG Message;
				BOOL bRes = GetMessage(&Message, 0, 0, 0);
				if (bRes > 0)
				{
					TranslateMessage(&Message);
					DispatchMessage(&Message);
				}
				else
				{
					break;
				}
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