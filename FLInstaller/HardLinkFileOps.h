#pragma once

#include <windows.h>
#include <string.h>

inline bool GetFileLinkCount(const char* path, DWORD& count)
{
	HANDLE file = CreateFileA(path, FILE_READ_ATTRIBUTES,
		FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
	if (file == INVALID_HANDLE_VALUE)
		return false;
	BY_HANDLE_FILE_INFORMATION info;
	bool ok = GetFileInformationByHandle(file, &info) != 0;
	DWORD error = GetLastError();
	CloseHandle(file);
	SetLastError(error);
	if (ok)
		count = info.nNumberOfLinks;
	return ok;
}

inline bool DeleteFileSafely(const char* path)
{
	if (DeleteFileA(path))
		return true;
	DWORD deleteError = GetLastError();
	DWORD attributes = GetFileAttributesA(path);
	if (attributes == INVALID_FILE_ATTRIBUTES)
		return false;
	if (!(attributes & FILE_ATTRIBUTE_READONLY))
	{
		SetLastError(deleteError);
		return false;
	}

	DWORD count;
	if (!GetFileLinkCount(path, count))
		return false;
	if (count > 1)
	{
		HANDLE file = CreateFileA(path, DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
			NULL, OPEN_EXISTING, 0, NULL);
		if (file == INVALID_HANDLE_VALUE)
			return false;
		// FileDispositionInfoEx is available on newer Windows versions only.
		typedef BOOL (WINAPI *SetFileInfoFn)(HANDLE, int, LPVOID, DWORD);
		SetFileInfoFn setFileInfo = reinterpret_cast<SetFileInfoFn>(
			GetProcAddress(GetModuleHandleA("kernel32.dll"), "SetFileInformationByHandle"));
		const int fileDispositionInfoEx = 21;
		const DWORD deleteFlag = 0x00000001;
		const DWORD posixSemantics = 0x00000002;
		const DWORD ignoreReadOnly = 0x00000010;
		DWORD flags = deleteFlag | posixSemantics | ignoreReadOnly;
		bool ok = false;
		if (setFileInfo)
			ok = setFileInfo(file, fileDispositionInfoEx, &flags, sizeof(flags)) != 0;
		else
			SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
		DWORD error = GetLastError();
		CloseHandle(file);
		SetLastError(error);
		return ok;
	}

	if (!SetFileAttributesA(path, attributes & ~FILE_ATTRIBUTE_READONLY))
		return false;
	if (DeleteFileA(path))
		return true;
	DWORD error = GetLastError();
	if (!SetFileAttributesA(path, attributes))
		return false;
	SetLastError(error);
	return false;
}

inline bool CopyFileOrLink(const char* source, const char* target, bool hardLink)
{
	char sourcePath[MAX_PATH], targetPath[MAX_PATH];
	DWORD sourceLength = GetFullPathNameA(source, MAX_PATH, sourcePath, NULL);
	DWORD targetLength = GetFullPathNameA(target, MAX_PATH, targetPath, NULL);
	if (!sourceLength || !targetLength)
		return false;
	if (sourceLength >= MAX_PATH || targetLength >= MAX_PATH)
	{
		SetLastError(ERROR_FILENAME_EXCED_RANGE);
		return false;
	}
	if (_stricmp(sourcePath, targetPath) == 0)
	{
		SetLastError(ERROR_INVALID_PARAMETER);
		return false;
	}
	DWORD attributes = GetFileAttributesA(source);
	if (attributes == INVALID_FILE_ATTRIBUTES)
		return false;
	if (attributes & FILE_ATTRIBUTE_DIRECTORY)
	{
		SetLastError(ERROR_ACCESS_DENIED);
		return false;
	}
	DWORD targetAttributes = GetFileAttributesA(target);
	if (targetAttributes != INVALID_FILE_ATTRIBUTES)
	{
		HANDLE sourceFile = CreateFileA(source, FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
			NULL, OPEN_EXISTING, 0, NULL);
		if (sourceFile == INVALID_HANDLE_VALUE)
			return false;
		HANDLE targetFile = CreateFileA(target, FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
			NULL, OPEN_EXISTING, 0, NULL);
		if (targetFile == INVALID_HANDLE_VALUE)
		{
			CloseHandle(sourceFile);
			return false;
		}
		BY_HANDLE_FILE_INFORMATION sourceInfo = {}, targetInfo = {};
		bool inspected = GetFileInformationByHandle(sourceFile, &sourceInfo) &&
			GetFileInformationByHandle(targetFile, &targetInfo);
		DWORD error = GetLastError();
		CloseHandle(sourceFile);
		CloseHandle(targetFile);
		if (!inspected)
		{
			SetLastError(error);
			return false;
		}
		if (sourceInfo.dwVolumeSerialNumber == targetInfo.dwVolumeSerialNumber &&
			sourceInfo.nFileIndexHigh == targetInfo.nFileIndexHigh && sourceInfo.nFileIndexLow == targetInfo.nFileIndexLow)
		{
			SetLastError(ERROR_INVALID_PARAMETER);
			return false;
		}
		if (!DeleteFileSafely(target))
			return false;
	}
	else if (GetLastError() != ERROR_FILE_NOT_FOUND && GetLastError() != ERROR_PATH_NOT_FOUND)
		return false;
	if (hardLink && !(attributes & FILE_ATTRIBUTE_READONLY) && CreateHardLinkA(target, source, NULL))
		return true;
	return CopyFileA(source, target, TRUE) != 0;
}

inline bool DetachFileForWrite(const char* path)
{
	DWORD count;
	if (!GetFileLinkCount(path, count))
		return false;
	if (count <= 1)
		return true;

	DWORD attributes = GetFileAttributesA(path);
	if (attributes == INVALID_FILE_ATTRIBUTES)
		return false;
	if (attributes & FILE_ATTRIBUTE_READONLY)
	{
		SetLastError(ERROR_ACCESS_DENIED);
		return false;
	}

	char fullPath[MAX_PATH], directory[MAX_PATH], temporary[MAX_PATH];
	DWORD length = GetFullPathNameA(path, MAX_PATH, fullPath, NULL);
	if (!length)
		return false;
	if (length >= MAX_PATH)
	{
		SetLastError(ERROR_FILENAME_EXCED_RANGE);
		return false;
	}
	strcpy_s(directory, fullPath);
	char* separator = strrchr(directory, '\\');
	if (!separator)
	{
		SetLastError(ERROR_INVALID_NAME);
		return false;
	}
	separator[1] = '\0';
	if (!GetTempFileNameA(directory, "flm", 0, temporary))
		return false;
	bool ok = CopyFileA(path, temporary, FALSE) != 0 &&
		MoveFileExA(temporary, path, MOVEFILE_REPLACE_EXISTING) != 0;
	DWORD error = GetLastError();
	if (!ok && !DeleteFileSafely(temporary))
		return false;
	SetLastError(error);
	return ok;
}

inline bool SetFileReadOnlySafely(const char* path, bool readOnly)
{
	DWORD attributes = GetFileAttributesA(path);
	if (attributes == INVALID_FILE_ATTRIBUTES)
		return false;
	if (!!(attributes & FILE_ATTRIBUTE_READONLY) == readOnly)
		return true;
	DWORD count;
	if (!GetFileLinkCount(path, count))
		return false;
	if (count > 1)
	{
		// Linked files intentionally remain writable rather than changing the source.
		if (readOnly)
			return true;
		if (!DetachFileForWrite(path))
			return false;
	}
	return SetFileAttributesA(path, readOnly ? attributes | FILE_ATTRIBUTE_READONLY :
		attributes & ~FILE_ATTRIBUTE_READONLY) != 0;
}
