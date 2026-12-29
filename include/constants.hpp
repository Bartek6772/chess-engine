#pragma once
#include <cassert>

constexpr int BoardLength = 8;
constexpr int BoardSize = BoardLength * BoardLength;

constexpr int MaxPiecesCount = 12;
constexpr int MaxSearchDepth = 64;
constexpr int MaxEnginePLY = 2 * MaxSearchDepth;
constexpr int MaxMovesPerGame = 1024;

// Random seeds
constexpr int HashesSeed = 2026;
