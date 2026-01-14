#include <Windows.h>
#include <TlHelp32.h>
#include <iostream>
#include <string>

DWORD FindProcessByName(const wchar_t* processName) {
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE) {
        return 0;
    }

    PROCESSENTRY32W pe32 = { sizeof(PROCESSENTRY32W) };

    if (Process32FirstW(hSnapshot, &pe32)) {
        do {
            if (_wcsicmp(pe32.szExeFile, processName) == 0) {
                CloseHandle(hSnapshot);
                return pe32.th32ProcessID;
            }
        } while (Process32NextW(hSnapshot, &pe32));
    }

    CloseHandle(hSnapshot);
    return 0;
}

bool InjectDLL(DWORD processId, const char* dllPath) {
    // Open target process
    HANDLE hProcess = OpenProcess(
        PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
        PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ,
        FALSE,
        processId
    );

    if (!hProcess) {
        std::cerr << "Failed to open process. Error: " << GetLastError() << std::endl;
        return false;
    }

    // Allocate memory in target process
    size_t pathLen = strlen(dllPath) + 1;
    LPVOID remotePath = VirtualAllocEx(
        hProcess,
        nullptr,
        pathLen,
        MEM_COMMIT | MEM_RESERVE,
        PAGE_READWRITE
    );

    if (!remotePath) {
        std::cerr << "Failed to allocate memory. Error: " << GetLastError() << std::endl;
        CloseHandle(hProcess);
        return false;
    }

    // Write DLL path to target process
    if (!WriteProcessMemory(hProcess, remotePath, dllPath, pathLen, nullptr)) {
        std::cerr << "Failed to write memory. Error: " << GetLastError() << std::endl;
        VirtualFreeEx(hProcess, remotePath, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return false;
    }

    // Get LoadLibraryA address
    HMODULE hKernel32 = GetModuleHandleA("kernel32.dll");
    LPVOID loadLibraryAddr = (LPVOID)GetProcAddress(hKernel32, "LoadLibraryA");

    if (!loadLibraryAddr) {
        std::cerr << "Failed to get LoadLibraryA address." << std::endl;
        VirtualFreeEx(hProcess, remotePath, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return false;
    }

    // Create remote thread
    HANDLE hThread = CreateRemoteThread(
        hProcess,
        nullptr,
        0,
        (LPTHREAD_START_ROUTINE)loadLibraryAddr,
        remotePath,
        0,
        nullptr
    );

    if (!hThread) {
        std::cerr << "Failed to create remote thread. Error: " << GetLastError() << std::endl;
        VirtualFreeEx(hProcess, remotePath, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return false;
    }

    // Wait for thread to complete
    WaitForSingleObject(hThread, INFINITE);

    // Check if DLL was loaded successfully
    DWORD exitCode = 0;
    GetExitCodeThread(hThread, &exitCode);

    // Cleanup
    CloseHandle(hThread);
    VirtualFreeEx(hProcess, remotePath, 0, MEM_RELEASE);
    CloseHandle(hProcess);

    return exitCode != 0;
}

int main(int argc, char* argv[]) {
    std::cout << "=== StarASIA Injector ===" << std::endl;

    // Get DLL path
    std::string dllPath;
    if (argc > 1) {
        dllPath = argv[1];
    } else {
        // Default: same directory as injector
        char currentPath[MAX_PATH];
        GetModuleFileNameA(nullptr, currentPath, MAX_PATH);

        std::string exePath(currentPath);
        size_t lastSlash = exePath.find_last_of("\\/");
        if (lastSlash != std::string::npos) {
            dllPath = exePath.substr(0, lastSlash + 1) + "StarASIA.dll";
        } else {
            dllPath = "StarASIA.dll";
        }
    }

    std::cout << "[*] DLL Path: " << dllPath << std::endl;

    // Check if DLL exists
    if (GetFileAttributesA(dllPath.c_str()) == INVALID_FILE_ATTRIBUTES) {
        std::cerr << "[!] DLL file not found!" << std::endl;
        std::cout << "Press Enter to exit...";
        std::cin.get();
        return 1;
    }

    // Find game process
    std::cout << "[*] Searching for StarASIA process..." << std::endl;

    DWORD processId = 0;
    const wchar_t* processNames[] = {
        L"StarASIA.exe",
        L"BlueProtocol.exe",
        L"BlueProtocol-Win64-Shipping.exe"
    };

    for (const auto& name : processNames) {
        processId = FindProcessByName(name);
        if (processId) {
            std::wcout << L"[+] Found process: " << name << L" (PID: " << processId << L")" << std::endl;
            break;
        }
    }

    if (!processId) {
        std::cout << "[!] Game process not found. Make sure the game is running." << std::endl;
        std::cout << "Press Enter to exit...";
        std::cin.get();
        return 1;
    }

    // Inject DLL
    std::cout << "[*] Injecting DLL..." << std::endl;

    if (InjectDLL(processId, dllPath.c_str())) {
        std::cout << "[+] DLL injected successfully!" << std::endl;
    } else {
        std::cerr << "[!] Failed to inject DLL!" << std::endl;
        std::cout << "Press Enter to exit...";
        std::cin.get();
        return 1;
    }

    std::cout << "[*] Done. You can close this window." << std::endl;
    Sleep(2000);
    return 0;
}
