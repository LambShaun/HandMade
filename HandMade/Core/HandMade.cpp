#include<Windows.h>
/*
struct tagWNDCLASSW {
	UINT      style;
	WNDPROC   lpfnWndProc;
	int       cbClsExtra;
	int       cbWndExtra;
	HINSTANCE hInstance;
	HICON     hIcon;
	HCURSOR   hCursor;
	HBRUSH    hbrBackground;
	LPCWSTR   lpszMenuName;
	LPCWSTR   lpszClassName;
} WNDCLASSW, * PWNDCLASSW, * NPWNDCLASSW, * LPWNDCLASSW;
*/


LRESULT Wndproc(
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
			OutputDebugStringA("WM_SIZE\n");
		} break;
		
		case WM_DESTROY:
		{
			OutputDebugStringA("WM_DESTROY\n");
		} break;
		
		case WM_CLOSE:
		{
			OutputDebugStringA("WM_CLOSE\n");
		} break;

		case WM_ACTIVATEAPP:
		{
			OutputDebugStringA("WM_ACTIVATEAPP\n");
		} break;

		case WM_PAINT:
		{
			PAINTSTRUCT Paint;
			HDC DeviceContext = BeginPaint(Window, &Paint);
			int X = Paint.rcPaint.left;
			int Y = Paint.rcPaint.top;
			int HEIGHT = Paint.rcPaint.bottom - Paint.rcPaint.top;
			int WIDTH = Paint.rcPaint.right - Paint.rcPaint.left;
			static DWORD Operation = WHITENESS;
			PatBlt(DeviceContext,X,Y,WIDTH,HEIGHT,Operation);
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

	// TOODO(Shaun):Check if HREDRAW|VREDRAW|OWNDC still matter;
	WindowClass.style = CS_OWNDC|CS_HREDRAW|CS_VREDRAW;
	WindowClass.lpfnWndProc = Wndproc;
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
			for (;;)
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

		}
	}
	else
	{
		//TOODO(Shaun):Logging
	}
	return (0);
}