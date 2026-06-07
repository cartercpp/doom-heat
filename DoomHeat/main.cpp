#include <iostream>
#include <format>
#include <vector>
#include <random>
#include <algorithm>
#include <thread>
#include <stop_token>
#define NOMINMAX
#include <Windows.h>

enum class CELL{BLACK, DEEP_RED, RED, ORANGE, YELLOW, WHITE};

int main()
{
	HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);

	CONSOLE_CURSOR_INFO info;
	GetConsoleCursorInfo(h, &info);
	info.bVisible = false;
	if (!SetConsoleCursorInfo(h, &info))
	{
		const DWORD err = GetLastError();
		std::cerr << std::format("Failed to disable mouse flickering (Error {})", err);
		return 1;
	}

	DWORD mode;
	GetConsoleMode(h, &mode);
	if (!SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING))
	{
		const DWORD err = GetLastError();
		std::cerr << std::format("Failed to enable virtual terminal processing (Error {})", err);
		return 1;
	}

	auto moveCursor = [&h](int row, int column) {
		COORD pos{ .X = static_cast<SHORT>(column), .Y = static_cast<SHORT>(row) };
		SetConsoleCursorPosition(h, pos);
	};

	constexpr int rows = 25,
				  columns = 35;

	std::random_device rd;
	std::uniform_int_distribution<int> dist1(0, 1), dist2(-1, 1);

	std::vector<std::vector<CELL>> grid(rows, std::vector<CELL>(columns, CELL::WHITE));

	std::jthread render{ [&](std::stop_token st) {
		while (!st.stop_requested())
		{
			for (int row = rows - 2; row >= 0; --row)
			{
				moveCursor(row, 0);

				for (int column = 0; column < columns; ++column)
				{
					const int belowRow = row + 1;
					int belowColumn = column + dist2(rd);
					while ((belowColumn < 0) || (belowColumn >= columns))
						belowColumn = column + dist2(rd);

					const int n
						= std::max(static_cast<int>(grid[belowRow][belowColumn]) - dist1(rd), 0);
					grid[row][column] = static_cast<CELL>(n);

					switch (grid[row][column])
					{
					case CELL::BLACK:
						std::cout << "\x1b[38;2;0;0;0m";
						break;
					case CELL::DEEP_RED:
						std::cout << "\x1b[38;2;128;0;0m";
						break;
					case CELL::RED:
						std::cout << "\x1b[38;2;255;0;0m";
						break;
					case CELL::ORANGE:
						std::cout << "\x1b[38;2;255;130;0m";
						break;
					case CELL::YELLOW:
						std::cout << "\x1b[38;2;255;230;0m";
						break;
					case CELL::WHITE:
						std::cout << "\x1b[38;2;255;255;255m";
						break;
					}

					std::cout << 'o';
				}
			}

			std::this_thread::sleep_for(std::chrono::milliseconds(33));
		}
	} };
	std::cin.get();
}