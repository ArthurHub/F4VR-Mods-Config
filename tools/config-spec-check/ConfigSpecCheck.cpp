#include "ConfigSpecCheck.h"

#include <atomic>
#include <format>

#include <Windows.h>

#include "model/SettingValues.h"
#include "spec/ConfigSpecLoader.h"
#include "spec/ConfigSpecStore.h"

namespace mods_config::spec_check
{
    namespace
    {
        /**
         * A folder of its own under the system's temp folder, deleted with its files as it goes.
         */
        struct TempFolder
        {
            std::filesystem::path path;

            TempFolder()
            {
                static std::atomic<int> next{ 0 };
                path = std::filesystem::temp_directory_path() / std::format("ModsConfigSpecCheck_{}_{}", GetCurrentProcessId(), next++);
                std::filesystem::create_directories(path);
            }

            ~TempFolder()
            {
                std::error_code error;
                std::filesystem::remove_all(path, error);
            }

            TempFolder(const TempFolder&) = delete;
            TempFolder& operator=(const TempFolder&) = delete;
        };

        /**
         * A problem of the config spec as one line: its severity, the row and where it is, and what is wrong.
         */
        std::string problemLine(const model::Problem& problem)
        {
            const auto severity = problem.severity == model::Severity::Error ? "error" : "warning";
            std::string place = problem.row;
            if (!problem.where.empty()) {
                place += std::format(" ({})", problem.where);
            }
            if (!problem.path.empty()) {
                place += std::format(" [{}]", problem.path);
            }
            return std::format("{}: {}: {}", severity, place, problem.message);
        }

        /**
         * A value as a line shows it: a text in quotes, a bool as true or false.
         */
        std::string valueText(const model::Value& value)
        {
            return std::visit(
                [](const auto& held) -> std::string {
                    using T = std::decay_t<decltype(held)>;
                    if constexpr (std::is_same_v<T, std::string>) {
                        return std::format("\"{}\"", held);
                    } else if constexpr (std::is_same_v<T, bool>) {
                        return held ? "true" : "false";
                    } else {
                        return std::format("{}", held);
                    }
                },
                value);
        }

        /**
         * Each setting of the items, in the groups too, as the menu reads it from the files: one kept in a file the
         * request gives is available, valid, and at its default. A setting kept elsewhere, as a global or a state of the
         * mod's client, and a choice whose options the game or the mod's client gives, are not read here.
         */
        void checkSettings(const std::vector<model::Item>& items, spec::ConfigSpecStore& store, const std::map<std::string, std::filesystem::path>& files,
            std::vector<std::string>& findings)
        {
            for (const auto& item : items) {
                if (const auto* group = std::get_if<model::Group>(&item)) {
                    checkSettings(group->items, store, files, findings);
                    continue;
                }
                const auto* setting = std::get_if<model::Setting>(&item);
                const auto* storage = setting ? std::get_if<model::FileStorage>(&setting->storage) : nullptr;
                if (!storage || !files.contains(storage->file)) {
                    continue;
                }
                const auto& source = files.at(storage->file);
                // a choice whose options the game or the mod's DLL gives has none here, so the menu has no value of it;
                // that its file has its key the loader checked
                if (setting->valueOptions.clientOptions || setting->valueOptions.gameOptions) {
                    continue;
                }
                const auto read = store.value(*setting);
                const auto defaultValue = store.defaultValue(*setting);
                if (!read.available) {
                    findings.push_back(std::format("error: setting '{}' is not available: {}", setting->id, read.reason));
                } else if (read.invalid) {
                    findings.push_back(std::format("error: setting '{}' is not valid in {}: {}", setting->id, source.string(), read.reason));
                } else if (defaultValue && !model::sameValue(read.value, *defaultValue)) {
                    findings.push_back(std::format("error: setting '{}' has the default {}, and {} has {}",
                        setting->id,
                        valueText(*defaultValue),
                        source.string(),
                        valueText(read.value)));
                }
            }
        }

        void checkPages(const std::vector<model::Page>& pages, spec::ConfigSpecStore& store, const std::map<std::string, std::filesystem::path>& files,
            std::vector<std::string>& findings)
        {
            for (const auto& page : pages) {
                checkSettings(page.items, store, files, findings);
                checkPages(page.pages, store, files, findings);
            }
        }
    }

    /**
     * Read a mod's config spec as Mods Config FO4 VR reads it in the game, with the mod's own files in the places the
     * config spec names, and say what is wrong: each problem the menu reports to the author, a key a file does not
     * have, and a setting whose file holds another value than its default. Empty when nothing is. A file of My Games the
     * request does not give is not there, as before the mod first runs, and its settings are not checked. Read as the
     * request's game, of no known version, where it gives one.
     */
    std::vector<std::string> checkConfigSpec(const Request& request)
    {
        std::vector<std::string> findings;
        const auto specFile = request.specFolder / "spec.json";
        spec::PluginChecks checks;
        if (request.isVR) {
            checks.game = spec::RunningGame{ .isVR = *request.isVR, .version = {} };
        }
        const auto alone = spec::loadConfigSpecFile(specFile, {}, checks);
        if (!alone) {
            findings.push_back(std::format("error: {}: {}", specFile.string(), alone.error()));
            return findings;
        }

        // the mod's files where the config spec reads them: its own Data tree, and a My Games folder of their own
        const TempFolder root;
        const spec::FileFolders folders{ .data = request.dataFolder.empty() ? root.path / "Data" : request.dataFolder, .myGames = root.path / "My Games" };
        for (const auto& [name, source] : request.files) {
            const auto file = alone->files.find(name);
            if (file == alone->files.end()) {
                findings.push_back(std::format("error: the config spec has no file '{}', which {} is given for", name, source.string()));
                continue;
            }
            if (file->second.root == model::FileRoot::Data) {
                findings.push_back(std::format("error: the file '{}' is in the game's Data folder, so it is read from the mod's Data tree (--data), not given", name));
                continue;
            }
            const auto target = folders.myGames / std::u8string(file->second.path.begin(), file->second.path.end());
            std::error_code error;
            std::filesystem::create_directories(target.parent_path(), error);
            if (!std::filesystem::copy_file(source, target, std::filesystem::copy_options::overwrite_existing, error)) {
                findings.push_back(std::format("error: {} cannot be read: {}", source.string(), error.message()));
            }
        }
        if (!findings.empty()) {
            return findings;
        }

        auto mod = spec::loadConfigSpecFile(specFile, {}, checks, folders);
        if (!mod) {
            findings.push_back(std::format("error: {}: {}", specFile.string(), mod.error()));
            return findings;
        }
        mod->folder = request.specFolder.filename().string();
        if (!mod->notAvailable.empty()) {
            findings.push_back(std::format("error: the config spec is not available: {}", mod->notAvailable));
        }
        for (const auto& problem : mod->problems) {
            findings.push_back(problemLine(problem));
        }

        spec::ConfigSpecStore store(folders.data, folders.myGames);
        store.open(*mod);
        checkSettings(mod->frontPage.items, store, request.files, findings);
        checkPages(mod->pages, store, request.files, findings);
        store.close();
        return findings;
    }
}
