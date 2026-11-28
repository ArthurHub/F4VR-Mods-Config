#include "TomlFile.h"

#include <algorithm>
#include <format>
#include <limits>
#include <optional>
#include <ranges>
#include <string_view>
#include <variant>

#include "core/common/TomlEditor.h"

using namespace mods_config;

namespace
{
    /**
     * A path as TOML writes it as a dotted key, `Panel.fScale`, for a reason.
     */
    std::string pathText(const std::span<const std::string> path)
    {
        return path | std::views::join_with('.') | std::ranges::to<std::string>();
    }

    /**
     * What a value of a type is, for a reason.
     */
    std::string_view typeName(const model::StoredType type)
    {
        switch (type) {
        case model::StoredType::Bool:
            return "true or false";
        case model::StoredType::Int:
            return "a whole number";
        case model::StoredType::Float:
            return "a number";
        case model::StoredType::String:
            return "a text";
        }
        return {};
    }

    /**
     * A node's value in a type, or no value when it is not of it. A whole number is a number too, and a whole
     * number has to fit in an int.
     */
    std::optional<model::Value> valueOf(const toml::node& node, const model::StoredType type)
    {
        switch (type) {
        case model::StoredType::Bool:
            if (const auto* value = node.as_boolean()) {
                return model::Value(value->get());
            }
            break;
        case model::StoredType::Int:
            if (const auto* value = node.as_integer(); value && value->get() >= std::numeric_limits<int>::min() && value->get() <= std::numeric_limits<int>::max()) {
                return model::Value(static_cast<int>(value->get()));
            }
            break;
        case model::StoredType::Float:
            if (const auto* value = node.as_floating_point()) {
                return model::Value(static_cast<float>(value->get()));
            }
            if (const auto* value = node.as_integer()) {
                return model::Value(static_cast<float>(value->get()));
            }
            break;
        case model::StoredType::String:
            if (const auto* value = node.as_string()) {
                return model::Value(value->get());
            }
            break;
        }
        return std::nullopt;
    }

    /**
     * A node as a reason shows it: a text in quotes, with no escapes, and any other value as TOML writes it.
     */
    std::string shownText(const toml::node& node)
    {
        if (const auto* text = node.as_string()) {
            return std::format("\"{}\"", text->get());
        }
        return common::TomlEditor::Value(node).text();
    }
}

namespace mods_config::spec
{
    /**
     * Takes the values of a text as the file's. A text that is no TOML has none, and the reason is returned: a
     * parse error says what is wrong, at which line and column.
     */
    std::expected<void, std::string> TomlFile::load(const std::string& text)
    {
        _table = {};
        auto table = common::parseToml(text, name());
        if (!table) {
            return std::unexpected(std::move(table.error()));
        }
        _table = std::move(*table);
        return {};
    }

    /**
     * Whether a text has any value: a key that is not a table, in any table. A text of comments and of tables with no
     * values has none, and a text that is no TOML has.
     */
    bool TomlFile::hasValues(const std::string& text) const
    {
        const auto table = common::parseToml(text, name());
        if (!table) {
            return true;
        }
        const auto holdsValue = [](this const auto& self, const toml::table& tables) -> bool {
            return std::ranges::any_of(tables, [&self](const auto& entry) {
                const auto* child = entry.second.as_table();
                return !child || self(*child);
            });
        };
        return holdsValue(*table);
    }

    /**
     * Whether the file has a value at a path of tables and a key, of any type, as it was last read or written.
     */
    bool TomlFile::contains(const std::span<const std::string> path) const
    {
        return static_cast<bool>(find(path));
    }

    /**
     * The value at a path of tables and a key, `["Panel", "fScale"]`, in a type, as the file was last read or
     * written. A value the file does not have, or that is not of the type, is not one, and the reason is
     * returned. A whole number is read as a number, and a number with a fraction is not a whole number.
     */
    std::expected<model::Value, std::string> TomlFile::value(const std::span<const std::string> path, const model::StoredType type) const
    {
        const auto node = find(path);
        if (!node) {
            return std::unexpected(std::format("{} is not in {}", pathText(path), name()));
        }
        auto value = valueOf(*node.node(), type);
        if (!value) {
            const auto what = type == model::StoredType::Int && node.is_integer() ? "which is too large"s : std::format("which is not {}", typeName(type));
            return std::unexpected(std::format("{} is {} in {}, {}", pathText(path), shownText(*node.node()), name(), what));
        }
        return std::move(*value);
    }

    /**
     * The value at a path of tables and a key as the TOML text it is written as, whatever its type, as the file was
     * last read or written: a table is inline, with its keys in the order the file has them. A value the file does not
     * have is none, and the reason is returned.
     */
    std::expected<std::string, std::string> TomlFile::tableText(const std::span<const std::string> path) const
    {
        const auto node = find(path);
        if (!node) {
            return std::unexpected(std::format("{} is not in {}", pathText(path), name()));
        }
        return common::TomlEditor::Value(*node.node()).text();
    }

    /**
     * A text with values set in it: each replaces the text of the one the text has, and one it does not have is
     * added, and a change of a table's text is written as the table. `common::TomlEditor` checks that each reads back.
     * A change that removes its key has `common::TomlEditor` take the key's lines out, after the values are set.
     * Returns the reason for a text that is no TOML, and for a value that cannot be set or a key that cannot be removed.
     */
    std::expected<std::string, std::string> TomlFile::edit(const std::string& text, const std::span<const Change> changes) const
    {
        common::TomlEditor editor(text, name());
        if (!editor.ok()) {
            return std::unexpected(editor.error());
        }

        std::vector<common::TomlEditor::Edit> edits;
        edits.reserve(changes.size());
        std::vector<const Change*> removed;
        for (const auto& change : changes) {
            const auto& [path, value, table, remove] = change;
            if (remove) {
                removed.push_back(&change);
                continue;
            }
            if (table) {
                // the table's text is a value of a document, which the edit writes as the table, in the order of its keys
                const auto& tableValue = std::get<std::string>(value);
                const auto document = common::parseToml(std::format("value = {}", tableValue));
                if (!document || !document->get("value")) {
                    return std::unexpected(std::format("{} cannot be written as {} in {}", pathText(path), tableValue, name()));
                }
                edits.push_back({ { path.begin(), path.end() }, common::TomlEditor::Value(*document->get("value")) });
                continue;
            }
            edits.push_back({ { path.begin(), path.end() },
                std::visit(
                    [](const auto& typed) {
                        return common::TomlEditor::Value(typed);
                    },
                    value) });
        }
        if (!edits.empty() && !editor.set(edits)) {
            return std::unexpected(editor.error());
        }
        for (const auto* change : removed) {
            const std::vector<std::string_view> path(change->path.begin(), change->path.end());
            if (!editor.remove(path)) {
                return std::unexpected(std::format("{} cannot be removed from {}: {}", pathText(change->path), name(), editor.error()));
            }
        }
        return editor.text();
    }

    /**
     * A path as a reason names it, as TOML writes it as a dotted key: `Panel.fScale`.
     */
    std::string TomlFile::pathName(const std::span<const std::string> path) const
    {
        return pathText(path);
    }

    /**
     * The node at a path of tables and a key, which is empty where the file has none.
     */
    toml::node_view<const toml::node> TomlFile::find(const std::span<const std::string> path) const
    {
        toml::node_view<const toml::node> node(_table);
        for (const auto& key : path) {
            node = node[key];
        }
        return node;
    }
}
