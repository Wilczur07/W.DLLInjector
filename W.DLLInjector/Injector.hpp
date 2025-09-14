#pragma once
#include <iostream>
#include <Windows.h>
#include <vector>
#include <Tlhelp32.h>
#include <atlconv.h>
#include <string>

class ProcessManager
{
private:
	bool _attached = false;


	HANDLE _modHandle = NULL;


public:

	DWORD ProcId;
	HANDLE ProcHandle = NULL;

	bool Attach(const CHAR* procName)
	{
		ProcId = GetProcId(procName);

		ProcHandle = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION | PROCESS_ALL_ACCESS, FALSE, ProcId);
		if (ProcHandle == NULL)
		{
			DWORD err = GetLastError();
			return false;
		}

		_modHandle = GetProcModHandle(procName);

		if (_modHandle == NULL)
		{
			return false;
		}

		//ModuleAddress = reinterpret_cast<DWORD64>(this->GetProcessModuleHandle(ProcessName));

		_attached = false;
		return true;
	}

	bool IsProcess64Bit(DWORD pid)
	{
		BOOL isWow64 = FALSE;
		HANDLE hProcess = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
		if (!hProcess)
			return false; // can’t open

		BOOL success = IsWow64Process(hProcess, &isWow64);
		CloseHandle(hProcess);

		if (!success)
			return false; // can’t query

		// On 64-bit Windows:
		//   isWow64 == TRUE  → 32-bit process
		//   isWow64 == FALSE → 64-bit process
		return !isWow64;
	}

	std::vector<PROCESSENTRY32> GetProcessesList(bool want64Bit = true)
	{
		std::vector<PROCESSENTRY32> list;

		HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
		if (hSnapshot == INVALID_HANDLE_VALUE)
			return list;

		PROCESSENTRY32 pe;
		pe.dwSize = sizeof(PROCESSENTRY32);

		if (Process32First(hSnapshot, &pe))
		{
			do {
				bool is64 = IsProcess64Bit(pe.th32ProcessID);
				if (is64 == want64Bit)
					list.push_back(pe);
			} while (Process32Next(hSnapshot, &pe));
		}

		CloseHandle(hSnapshot);
		return list;
	}

	DWORD GetProcId(const CHAR* procName)
	{
		PROCESSENTRY32 ProcessInfoPE;
		ProcessInfoPE.dwSize = sizeof(PROCESSENTRY32);
		HANDLE hSnapshot = CreateToolhelp32Snapshot(15, 0);
		Process32First(hSnapshot, &ProcessInfoPE);
		do {
			if (strcmp(ProcessInfoPE.szExeFile, procName) == 0)
			{
				CloseHandle(hSnapshot);
				return ProcessInfoPE.th32ProcessID;
			}
		} while (Process32Next(hSnapshot, &ProcessInfoPE));
		CloseHandle(hSnapshot);
		return 0;
	}

	HMODULE GetProcModHandle(const CHAR* modName)
	{
		MODULEENTRY32 ModuleInfoPE;
		ModuleInfoPE.dwSize = sizeof(MODULEENTRY32);
		HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, this->ProcId);
		Module32First(hSnapshot, &ModuleInfoPE);
		USES_CONVERSION;
		do {
			if (strcmp(ModuleInfoPE.szModule, modName) == 0)
			{
				CloseHandle(hSnapshot);
				return ModuleInfoPE.hModule;
			}
		} while (Module32Next(hSnapshot, &ModuleInfoPE));
		CloseHandle(hSnapshot);
		return 0;
	}


	template <typename ReadType>
	bool ReadMemory(DWORD64 Address, ReadType& Value, int Size)
	{
		//_is_invalid(hProcess, false);
		//_is_invalid(ProcessID, false);

		if (ReadProcessMemory(ProcHandle, reinterpret_cast<LPCVOID>(Address), &Value, Size, 0))
			return true;
		return false;
	}

	template <typename ReadType>
	bool ReadMemory(DWORD64 Address, ReadType& Value)
	{
		//_is_invalid(hProcess, false);
		//_is_invalid(ProcessID, false);

		if (ReadProcessMemory(ProcHandle, reinterpret_cast<LPCVOID>(Address), &Value, sizeof(ReadType), 0))
			return true;
		return false;
	}

	template <typename ReadType>
	bool WriteMemory(DWORD64 Address, ReadType& Value, int Size)
	{
		//_is_invalid(hProcess, false);
		//_is_invalid(ProcessID, false);

		if (WriteProcessMemory(ProcHandle, reinterpret_cast<LPCVOID>(Address), &Value, Size, 0))
			return true;
		return false;
	}

	template <typename ReadType>
	bool WriteMemory(DWORD64 Address, ReadType& Value)
	{
		//_is_invalid(hProcess, false);
		//_is_invalid(ProcessID, false);

		if (WriteProcessMemory(ProcHandle, reinterpret_cast<LPVOID>(Address), &Value, sizeof(ReadType), 0))
			return true;
		return false;
	}


};

inline ProcessManager ProcessMgr;

BOOL InjectDLLSimple(const CHAR* procName, const CHAR* dllPath)
{
	if (!ProcessMgr.Attach(procName))
	{
		return FALSE;
	}

	void* loc = VirtualAllocEx(ProcessMgr.ProcHandle, 0, MAX_PATH, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);

	WriteProcessMemory(ProcessMgr.ProcHandle, loc, dllPath, strlen(dllPath) + 1, 0);

	HANDLE hThread = CreateRemoteThread(ProcessMgr.ProcHandle, 0, 0, (LPTHREAD_START_ROUTINE)LoadLibrary, loc, 0, 0);

	if (hThread == NULL)
	{
		return FALSE;
	}

	CloseHandle(hThread);
	CloseHandle(ProcessMgr.ProcHandle);

	return TRUE;
}