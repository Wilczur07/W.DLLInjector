#include "Menu.hpp"

INT main()
{
	HWND console = GetConsoleWindow();
	ShowWindow(console, SW_HIDE);

	UpdateProcessesList();

	LoadSettings();

	Gui.NewWindow("W | DLL INJECTOR", Vec2(600, 600), [&]() {
		Render();
    }, false);
}