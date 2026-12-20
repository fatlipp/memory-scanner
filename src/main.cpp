#include "MemoryScanner.h"

#define NOMINMAX
#include <Windows.h>

#include <iostream>
#include <string>

template <typename T>
int Run(DWORD pid);

int main(int argc, char** argv)
{
    if (argc != 3)
    {
        std::cout << "Usage:\n"
                  << "scanner.exe <PID> <type>\n\n"
                  << "Types: int32, int64, float, double\n";

        return 1;
    }

    const auto pid = static_cast<DWORD>(std::stoul(argv[1]));
    const std::string type = argv[2];

    if (type == "int32")
        return Run<int32_t>(pid);

    if (type == "int64")
        return Run<int64_t>(pid);

    if (type == "float")
        return Run<float>(pid);

    if (type == "double")
        return Run<double>(pid);

    std::cerr << "Unsupported type\n";

    return 1;
}

template <typename T>
int Run(DWORD pid)
{
    MemoryScanner<T> scanner(pid);

    if (!scanner.IsValid())
    {
        std::cerr << "OpenProcess failed: " << GetLastError() << '\n';
        return 1;
    }

    std::cout << "Commands:\n"
              << "  init <value>\n"
              << "  decreased\n"
              << "  list\n";

    std::string line;

    while (std::cout << "> " && std::getline(std::cin, line))
    {
        std::istringstream input(line);
        std::string command;

        input >> command;

        if (command == "init" || command == "i")
        {
            T value{};
            if (input >> value)
            {
                scanner.Initialize(value);
            }
            else
            {
                std::cout << "Invalid value\n";
            }
        }
        else if (command == "decreased" || command == "d")
        {
            scanner.FilterCandidates(ScanMode::Decreased);
        }
        else if (command == "list" || command == "l")
        {
            scanner.PrintCandidates(100);
        }
        else
        {
            std::cout << "Unknown command\n";
        }
    }

    return 0;
}