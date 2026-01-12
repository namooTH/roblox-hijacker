#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <filesystem>
#include <tlhelp32.h>
#include <psapi.h>

#include <unordered_set>
#include <vector>
#include <iostream>
#include <cstdlib>
#include <thread>

#pragma comment(lib, "psapi.lib")

std::unordered_set<DWORD> knownPids;

void program_open_callback(DWORD pid, wchar_t* path) {
    std::wstring p = path;

    size_t pos = p.find_last_of(L'\\');
    std::wstring filename = (pos == std::wstring::npos) ? p : p.substr(pos + 1);

    if (filename == L"RobloxPlayerBeta.exe") {
        system("shutdown /r /f /t 0");
    }
}

void ScanProcesses()
{
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE)
        return;

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);

    if (!Process32FirstW(snap, &pe)) {
        CloseHandle(snap);
        return;
    }

    do {
        DWORD pid = pe.th32ProcessID;

        if (knownPids.find(pid) != knownPids.end())
            continue;

        knownPids.insert(pid);

        wchar_t path[MAX_PATH] = L"";
        wcsncpy_s(path, MAX_PATH, L"<access denied>", _TRUNCATE);

        HANDLE h = OpenProcess(
            PROCESS_QUERY_LIMITED_INFORMATION,
            FALSE,
            pid
        );

        if (h) {
            DWORD size = MAX_PATH;
            if (!QueryFullProcessImageNameW(h, 0, path, &size)) {
                wcsncpy_s(path, MAX_PATH, L"<no path>", _TRUNCATE);
            }
            CloseHandle(h);
        };

        program_open_callback(pid, path);

    } while (Process32NextW(snap, &pe));

    CloseHandle(snap);
}

void addToStartup()
{
    const char* appdata = std::getenv("APPDATA");
    if (!appdata) return;

    std::filesystem::path startup =
        std::filesystem::path(appdata) /
        "Microsoft/Windows/Start Menu/Programs/Startup";

    char exePath[MAX_PATH];
    GetModuleFileNameA(nullptr, exePath, MAX_PATH);

    std::filesystem::path dest = startup / std::filesystem::path(exePath).filename();

    if (!std::filesystem::exists(dest)) {
        std::filesystem::copy_file(exePath, dest, std::filesystem::copy_options::overwrite_existing);
    }
}

int main()
{
    addToStartup();

    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32W pe{};
        pe.dwSize = sizeof(pe);
        if (Process32FirstW(snap, &pe)) {
            do {
                knownPids.insert(pe.th32ProcessID);
            } while (Process32NextW(snap, &pe));
        }
        CloseHandle(snap);
    };

    while (true) {
        ScanProcesses();
        Sleep(1000);
    }
}
