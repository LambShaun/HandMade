#include<Windows.h>

int WINAPI 
WinMain(HINSTANCE hInstance,
	HINSTANCE hPrevInstance,
	LPSTR     lpCmdLine,
	int       nShowCmd)
{
	
	MessageBox(0,L"TEST", 0, MB_ICONWARNING|MB_OK);
	return (0);
}