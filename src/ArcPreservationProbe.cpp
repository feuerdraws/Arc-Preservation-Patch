#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winver.h>
#include <bcrypt.h>

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "version.lib")

namespace fs = std::filesystem;

static const wchar_t* kDefaultExe =
    L"C:\\Program Files\\WindowsApps\\TheBrowserCompany.Arc_1.137.1.2_x64__ttt1ap7aakyb4\\Arc.exe";

std::wstring Hex(const BYTE* data, size_t size) {
    std::wostringstream out;
    out << std::hex << std::setfill(L'0');
    for (size_t i = 0; i < size; ++i) out << std::setw(2) << (unsigned)data[i];
    return out.str();
}

bool Sha256(const fs::path& path, std::wstring& result) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;

    BCRYPT_ALG_HANDLE algorithm = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    DWORD objectSize = 0, returned = 0, hashSize = 0;
    std::vector<BYTE> object, digest;
    NTSTATUS status = BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0);
    if (status < 0) return false;

    status = BCryptGetProperty(algorithm, BCRYPT_OBJECT_LENGTH,
        reinterpret_cast<PUCHAR>(&objectSize), sizeof(objectSize), &returned, 0);
    if (status >= 0) status = BCryptGetProperty(algorithm, BCRYPT_HASH_LENGTH,
        reinterpret_cast<PUCHAR>(&hashSize), sizeof(hashSize), &returned, 0);
    if (status >= 0) {
        object.resize(objectSize);
        digest.resize(hashSize);
        status = BCryptCreateHash(algorithm, &hash, object.data(), objectSize, nullptr, 0, 0);
    }

    char buffer[64 * 1024];
    while (status >= 0 && file) {
        file.read(buffer, sizeof(buffer));
        const auto count = file.gcount();
        if (count > 0) {
            status = BCryptHashData(hash, reinterpret_cast<PUCHAR>(buffer),
                static_cast<ULONG>(count), 0);
        }
    }
    if (status >= 0 && !file.eof()) status = -1;
    if (status >= 0) status = BCryptFinishHash(hash, digest.data(), hashSize, 0);
    if (hash) BCryptDestroyHash(hash);
    BCryptCloseAlgorithmProvider(algorithm, 0);
    if (status < 0) return false;
    result = Hex(digest.data(), digest.size());
    return true;
}

std::wstring FileVersion(const fs::path& path) {
    DWORD ignored = 0;
    const DWORD size = GetFileVersionInfoSizeW(path.c_str(), &ignored);
    if (!size) return L"(no version resource)";
    std::vector<BYTE> data(size);
    if (!GetFileVersionInfoW(path.c_str(), 0, size, data.data())) return L"(version read failed)";
    VS_FIXEDFILEINFO* info = nullptr;
    UINT length = 0;
    if (!VerQueryValueW(data.data(), L"\\", reinterpret_cast<void**>(&info), &length) ||
        !info || length < sizeof(VS_FIXEDFILEINFO)) return L"(version unavailable)";
    std::wostringstream out;
    out << HIWORD(info->dwFileVersionMS) << L"."
        << LOWORD(info->dwFileVersionMS) << L"."
        << HIWORD(info->dwFileVersionLS) << L"."
        << LOWORD(info->dwFileVersionLS);
    return out.str();
}

bool ReadAt(std::ifstream& file, std::uint64_t offset, void* data, size_t size, std::uint64_t fileSize) {
    if (offset > fileSize || size > fileSize - offset) return false;
    file.clear();
    file.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
    return static_cast<bool>(file.read(static_cast<char*>(data), static_cast<std::streamsize>(size)));
}

void PrintPeInfo(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) { std::wcout << L"PE: unable to open\n"; return; }
    file.seekg(0, std::ios::end);
    const auto end = file.tellg();
    if (end < 0) { std::wcout << L"PE: unable to determine size\n"; return; }
    const auto fileSize = static_cast<std::uint64_t>(end);

    IMAGE_DOS_HEADER dos{};
    if (!ReadAt(file, 0, &dos, sizeof(dos), fileSize) || dos.e_magic != IMAGE_DOS_SIGNATURE ||
        dos.e_lfanew < 0) {
        std::wcout << L"PE: invalid DOS header\n"; return;
    }

    DWORD signature = 0;
    IMAGE_FILE_HEADER header{};
    const auto nt = static_cast<std::uint64_t>(dos.e_lfanew);
    if (!ReadAt(file, nt, &signature, sizeof(signature), fileSize) ||
        signature != IMAGE_NT_SIGNATURE ||
        !ReadAt(file, nt + sizeof(signature), &header, sizeof(header), fileSize)) {
        std::wcout << L"PE: invalid NT header\n"; return;
    }

    WORD magic = 0;
    const auto optionalOffset = nt + sizeof(signature) + sizeof(header);
    if (header.SizeOfOptionalHeader < sizeof(WORD) ||
        !ReadAt(file, optionalOffset, &magic, sizeof(magic), fileSize)) {
        std::wcout << L"PE: invalid optional header\n"; return;
    }

    DWORD entryPoint = 0;
    if (magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC) {
        IMAGE_OPTIONAL_HEADER64 opt{};
        if (header.SizeOfOptionalHeader < sizeof(opt) ||
            !ReadAt(file, optionalOffset, &opt, sizeof(opt), fileSize)) {
            std::wcout << L"PE: truncated PE32+ optional header\n"; return;
        }
        entryPoint = opt.AddressOfEntryPoint;
    } else if (magic == IMAGE_NT_OPTIONAL_HDR32_MAGIC) {
        IMAGE_OPTIONAL_HEADER32 opt{};
        if (header.SizeOfOptionalHeader < sizeof(opt) ||
            !ReadAt(file, optionalOffset, &opt, sizeof(opt), fileSize)) {
            std::wcout << L"PE: truncated PE32 optional header\n"; return;
        }
        entryPoint = opt.AddressOfEntryPoint;
    } else {
        std::wcout << L"PE: unknown optional-header magic 0x" << std::hex << magic << std::dec << L"\n";
        return;
    }

    std::wcout << L"PE machine: 0x" << std::hex << header.Machine << std::dec
        << L" | sections: " << header.NumberOfSections
        << L" | entry point RVA: 0x" << std::hex << entryPoint << std::dec << L"\n";

    const auto sectionOffset = optionalOffset + header.SizeOfOptionalHeader;
    if (header.NumberOfSections > 96) {
        std::wcout << L"Sections: skipped (implausible section count)\n"; return;
    }
    std::vector<IMAGE_SECTION_HEADER> sections(header.NumberOfSections);
    if (!sections.empty() && !ReadAt(file, sectionOffset, sections.data(),
        sections.size() * sizeof(IMAGE_SECTION_HEADER), fileSize)) {
        std::wcout << L"Sections: truncated section table\n"; return;
    }
    for (const auto& section : sections) {
        char name[9]{};
        for (size_t i = 0; i < 8; ++i) name[i] = static_cast<char>(section.Name[i]);
        std::wcout << L"  " << name
            << L" RVA=0x" << std::hex << section.VirtualAddress
            << L" virtual=0x" << section.Misc.VirtualSize
            << L" raw=0x" << section.SizeOfRawData << std::dec << L"\n";
    }
}

void PrintFileRecord(const fs::path& path) {
    std::wstring hash;
    std::wcout << path.filename().wstring() << L"\n"
        << L"  Version: " << FileVersion(path) << L"\n"
        << L"  SHA-256: ";
    if (Sha256(path, hash)) std::wcout << hash;
    else std::wcout << L"(hash failed)";
    std::wcout << L"\n";
}

int wmain(int argc, wchar_t** argv) {
    const fs::path exe = argc > 1 ? fs::path(argv[1]) : fs::path(kDefaultExe);
    std::error_code ec;
    if (!fs::is_regular_file(exe, ec)) {
        std::wcerr << L"Arc executable not found:\n" << exe.wstring()
            << L"\nPass the full path to Arc.exe as the first argument.\n";
        return 2;
    }

    const fs::path package = exe.parent_path();
    std::wcout << L"ARC PRESERVATION PROBE - READ ONLY\n"
        << L"Executable: " << exe.wstring() << L"\n"
        << L"Package directory: " << package.wstring() << L"\n\n"
        << L"MAIN EXECUTABLE\n";
    PrintFileRecord(exe);
    PrintPeInfo(exe);

    std::wcout << L"\nPACKAGE BINARY INVENTORY\n";
    size_t count = 0;
    fs::recursive_directory_iterator it(package, fs::directory_options::skip_permission_denied, ec), end;
    for (; it != end && count < 1000; it.increment(ec)) {
        if (ec) { ec.clear(); continue; }
        if (!it->is_regular_file(ec)) { ec.clear(); continue; }
        const auto ext = it->path().extension().wstring();
        if (_wcsicmp(ext.c_str(), L".exe") == 0 ||
            _wcsicmp(ext.c_str(), L".dll") == 0 ||
            _wcsicmp(ext.c_str(), L".winmd") == 0) {
            PrintFileRecord(it->path());
            ++count;
        }
    }
    std::wcout << L"\nInventory entries: " << count
        << (count == 1000 ? L" (limit reached)" : L"") << L"\n"
        << L"\nNo files were modified. Arc was not launched. Profile data was not accessed.\n";
    return 0;
}
