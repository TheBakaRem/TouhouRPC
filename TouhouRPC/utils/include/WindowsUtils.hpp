#pragma once

// Simplify Windows-related includes.
// IWYU pragma: begin_exports
#include <Windows.h>
#include <TlHelp32.h>
// IWYU pragma: end_exports

#include <string>
#include <cstdint>

using TouhouAddress = std::uintptr_t;

int ReadProcessMemoryInt(HANDLE processHandle, TouhouAddress address, int size = 4);
float ReadProcessMemoryFloat(HANDLE processHandle, TouhouAddress address, int size = 4);
std::string ReadProcessMemoryString(HANDLE processHandle, TouhouAddress address, int size = 4);
