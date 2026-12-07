// ModsConfigSpecCheck: checks a mod's config spec as Mods Config FO4 VR reads it, against the files the mod ships.
//
//     ModsConfigSpecCheck <config spec folder> [--data <folder>] [--file <name>=<path>]... [--game vr|flat]
//
//     ModsConfigSpecCheck data/mod/ModsConfigFO4/Config/MyMod --data data/mod --file config=data/config/MyMod.toml
//
// Prints each problem, one a line, and exits with 1 when there is one, 2 when the arguments are wrong, and 0 when none.

#include <cstdio>
#include <filesystem>
#include <iostream>

#include <Windows.h>

#include "ConfigSpecCheck.h"
#include "core/common/Texts.h"

namespace
{
    /**
     * The folder of this exe, which the panel's English, ModsConfigFO4_en.txt, ships beside.
     */
    std::filesystem::path exeFolder()
    {
        std::wstring path(MAX_PATH, L'\0');
        DWORD length;
        while ((length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()))) == path.size()) {
            path.resize(path.size() * 2);
        }
        path.resize(length);
        return std::filesystem::path(path).parent_path();
    }

    /**
     * Say how the tool is called, and give the exit code of arguments it can't take.
     */
    int usage(const std::string_view problem)
    {
        std::cerr << problem << "\n"
                  << "usage: ModsConfigSpecCheck <config spec folder> [--data <folder>] [--file <name>=<path>]... [--game vr|flat]\n"
                  << "  <config spec folder>  the folder of the mod's spec.json, as data/mod/ModsConfigFO4/Config/MyMod\n"
                  << "  --data <folder>       the mod's tree of the game's Data folder, as data/mod: its files of the Data folder and its choices of files\n"
                  << "  --file <name>=<path>  the file the mod ships for the config spec's file of My Games of that name, as config=data/config/MyMod.toml\n"
                  << "  --game vr|flat        read it as that game does: its conditions on the game and its texts by game. With none,\n"
                  << "                        every condition on the game holds, and a text by game is the VR one\n";
        return 2;
    }

    /**
     * An argument as UTF-8, from the UTF-16 Windows gives a program.
     */
    std::string utf8(const std::wstring_view text)
    {
        if (text.empty()) {
            return {};
        }
        const auto size = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
        std::string result(static_cast<std::size_t>(size), '\0');
        WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), result.data(), size, nullptr, nullptr);
        return result;
    }
}

int wmain(const int argc, wchar_t* argv[])
{
    // the menu's own log lines are for the game's log, not for this output
    f4cf::logger::internal::_logger->set_level(spdlog::level::off);
    f4cf::logger::internal::_rawLogger->set_level(spdlog::level::off);
    // the menu's texts in English, which its reasons are written in, from the file beside the exe
    f4cf::common::Texts::get().load("ModsConfigFO4", "en", exeFolder());

    mods_config::spec_check::Request request;
    for (int i = 1; i < argc; ++i) {
        const std::wstring_view argument = argv[i];
        if (argument == L"--data") {
            if (++i == argc) {
                return usage("--data needs a folder");
            }
            request.dataFolder = argv[i];
        } else if (argument == L"--file") {
            if (++i == argc) {
                return usage("--file needs <name>=<path>");
            }
            const std::wstring_view file = argv[i];
            const auto equals = file.find(L'=');
            if (equals == std::wstring_view::npos || equals == 0 || equals + 1 == file.size()) {
                return usage("--file needs <name>=<path>");
            }
            request.files.insert_or_assign(utf8(file.substr(0, equals)), std::filesystem::path(file.substr(equals + 1)));
        } else if (argument == L"--game") {
            if (++i == argc || (std::wstring_view(argv[i]) != L"vr" && std::wstring_view(argv[i]) != L"flat")) {
                return usage("--game needs vr or flat");
            }
            request.isVR = std::wstring_view(argv[i]) == L"vr";
        } else if (request.specFolder.empty()) {
            request.specFolder = argument;
        } else {
            return usage("more than one config spec folder");
        }
    }
    if (request.specFolder.empty()) {
        return usage("no config spec folder");
    }

    // the problems' texts are UTF-8, as the config spec's are
    SetConsoleOutputCP(CP_UTF8);
    const auto findings = mods_config::spec_check::checkConfigSpec(request);
    for (const auto& finding : findings) {
        std::cout << finding << "\n";
    }
    return findings.empty() ? 0 : 1;
}
