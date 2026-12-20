#pragma once

#define NOMINMAX
#include <Windows.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

enum class ScanMode
{
    Exact,
    Decreased
};

template <typename T>
struct Candidate
{
    uintptr_t address;
    T value;
};

template <typename T>
class MemoryScanner
{
public:
    MemoryScanner(DWORD pid);
    ~MemoryScanner();

public:
    void Initialize(T target);
    void FilterCandidates(ScanMode mode, T target = {});
    void PrintCount() const;
    void PrintCandidates(size_t limit) const;
    bool IsValid()
    {
        return _process != nullptr;
    }

private:
    static bool IsWriteableMemory(const MEMORY_BASIC_INFORMATION& mbi);

private:
    HANDLE _process = nullptr;
    bool _initialized = false;
    std::vector<Candidate<T>> _candidates;
};

template <typename T>
MemoryScanner<T>::MemoryScanner(DWORD pid)
{
    _process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid);
}

template <typename T>
MemoryScanner<T>::~MemoryScanner()
{
    if (_process)
    {
        CloseHandle(_process);
    }
}

template <typename T>
void MemoryScanner<T>::Initialize(T target)
{
    _candidates.clear();

    SYSTEM_INFO info{};
    GetSystemInfo(&info);

    auto address = reinterpret_cast<uintptr_t>(info.lpMinimumApplicationAddress);
    const auto maxAddress = reinterpret_cast<uintptr_t>(info.lpMaximumApplicationAddress);

    constexpr size_t chunkSize = 1024 * 1024;
    std::vector<uint8_t> buffer(chunkSize);

    while (address < maxAddress)
    {
        auto mbi = MEMORY_BASIC_INFORMATION{};
        if (!VirtualQueryEx(_process, reinterpret_cast<LPCVOID>(address), &mbi, sizeof(mbi)))
        {
            break;
        }

        const auto base = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
        if (IsWriteableMemory(mbi))
        {
            for (size_t offset = 0; offset < mbi.RegionSize; offset += chunkSize)
            {
                const size_t size = std::min(chunkSize, mbi.RegionSize - offset);

                SIZE_T bytesRead = 0;
                if (!ReadProcessMemory(_process, reinterpret_cast<LPCVOID>(base + offset), buffer.data(), size,
                                       &bytesRead))
                {
                    continue;
                }

                for (size_t i = 0; i + sizeof(T) <= bytesRead; i += sizeof(T))
                {
                    T value{};
                    std::memcpy(&value, buffer.data() + i, sizeof(T));
                    if (value == target)
                    {
                        _candidates.push_back({base + offset + i, value});
                    }
                }
            }
        }

        const auto next = base + mbi.RegionSize;
        if (next <= address)
        {
            break;
        }

        address = next;
    }

    _initialized = true;
    PrintCount();
}

template <typename T>
void MemoryScanner<T>::FilterCandidates(ScanMode mode, T target)
{
    if (!_initialized)
    {
        std::cout << "Perform first scan first\n";
        return;
    }

    auto it = std::remove_if( //
        _candidates.begin(), _candidates.end(),
        [&](Candidate<T>& candidate)
        {
            T current{};
            SIZE_T bytesRead = 0;

            if (!ReadProcessMemory(_process, reinterpret_cast<LPCVOID>(candidate.address), &current, sizeof(T),
                                   &bytesRead) ||
                bytesRead != sizeof(T))
            {
                return true;
            }

            bool keep = false;
            switch (mode)
            {
            case ScanMode::Exact:
                keep = current == target;
                break;

            case ScanMode::Decreased:
                keep = current < candidate.value;
                break;

            default:
                break;
            }

            if (keep)
            {
                candidate.value = current;
            }

            return !keep;
        });

    _candidates.erase(it, _candidates.end());

    PrintCount();
}

template <typename T>
bool MemoryScanner<T>::IsWriteableMemory(const MEMORY_BASIC_INFORMATION& mbi)
{
    if (mbi.State != MEM_COMMIT)
        return false;

    if (mbi.Protect & PAGE_GUARD)
        return false;

    switch (mbi.Protect & 0xFF)
    {
    case PAGE_READWRITE:
    case PAGE_WRITECOPY:
    case PAGE_EXECUTE_READWRITE:
    case PAGE_EXECUTE_WRITECOPY:
        return true;

    default:
        return false;
    }
}

template <typename T>
void MemoryScanner<T>::PrintCount() const
{
    std::cout << "Candidates: " << _candidates.size() << '\n';
}

template <typename T>
void MemoryScanner<T>::PrintCandidates(size_t limit) const
{
    const auto count = std::min(limit, _candidates.size());

    for (size_t i = 0; i < count; ++i)
    {
        const auto& candidate = _candidates[i];
        std::cout << "0x" << std::hex << std::uppercase << candidate.address << std::dec << " : " << candidate.value
                  << '\n';
    }

    PrintCount();
}