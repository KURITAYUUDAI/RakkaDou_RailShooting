#include "Game.h"

#include <memory>

// Windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	auto game = std::make_unique<Game>();
	game->Run();

	return 0;
}
