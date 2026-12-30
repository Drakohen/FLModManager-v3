#pragma once

#include <windows.h>

inline bool IsNewInstallation(HKEY userRoot, HKEY legacyRoot, const char* path)
{
	HKEY key;
	LONG result = RegOpenKeyExA(legacyRoot, path, 0, KEY_READ, &key);
	if (result == ERROR_SUCCESS)
	{
		RegCloseKey(key);
		return false;
	}
	if (result != ERROR_FILE_NOT_FOUND)
		return false;
	result = RegOpenKeyExA(userRoot, path, 0, KEY_READ, &key);
	if (result == ERROR_FILE_NOT_FOUND)
		return true;
	if (result != ERROR_SUCCESS)
		return false;
	DWORD subkeys = 0, values = 0;
	result = RegQueryInfoKeyA(key, NULL, NULL, NULL, &subkeys, NULL, NULL,
		&values, NULL, NULL, NULL, NULL);
	RegCloseKey(key);
	return result == ERROR_SUCCESS && subkeys == 0 && values == 0;
}
