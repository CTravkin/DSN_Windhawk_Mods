// Windhawk has no list length. A new row can contain only the fields edited
// by the user. Check all fields before counting a gap, including the first row.
template<class ReadRow>
void ScanCommandRows(ReadRow readRow) {
    constexpr int maxGap = 64;
    int empty = 0;
    for (int i = 0; empty <= maxGap && i < INT_MAX; ++i) {
        bool present = false;
        const auto read = [&](PCWSTR key) {
            const auto field = WindhawkUtils::StringSetting::make(key, i);
            if (*field.get()) present = true;
            return std::wstring(field.get());
        };
        const auto flag = [&](PCWSTR key) {
            const bool value = Wh_GetIntSetting(key, i) != 0;
            if (value) present = true;
            return value;
        };
        readRow(i, read, flag);
        empty = present ? 0 : empty + 1;
    }
}

Additional::List ReadAdditional() {
    Additional::List commands;
    if (!Wh_GetIntSetting(L"additionalEnabled")) return commands;
    ScanCommandRows([&](int i, auto read, auto) {
        auto id = Additional::Trim(read(L"additional[%d].id"));
        auto name = read(L"additional[%d].name");
        auto icon = read(L"additional[%d].icon");
        auto path = Additional::Expand(read(L"additional[%d].command.path"));
        auto arguments = read(L"additional[%d].command.arguments");
        auto directory = Additional::Expand(read(L"additional[%d].command.directory"));
        if (id.empty() && name.empty() && path.empty()) return;
        auto command = std::make_shared<Additional::Command>();
        command->id = std::move(id);
        command->name = std::move(name);
        command->icon = std::move(icon);
        command->path = std::move(path);
        command->arguments = std::move(arguments);
        command->directory = std::move(directory);
        if (Additional::Find(commands, command->id)) {
            Wh_Log(L"Duplicate additional command identifier at row %d. Keeping the first entry", i + 1);
            command->id.clear();
        }
        command->caption = Additional::Fallback(command->path, command->id);
        commands.push_back(std::move(command));
    });
    return commands;
}

Layout::Tree ReadLayout(Settings& next) {
    auto const& additional = next.additional;
    using namespace Layout;
    std::vector<Item> items;
    for (const auto& entry : catalog) items.push_back({{entry.uid}, entry.parent, entry.group});
    for (auto const& command : additional)
        items.push_back({{command->id, Source::Custom}, -1, static_cast<int>(std::size(sectionEnabledKeys))});
    const auto lookup = [&](std::wstring_view value) -> Id {
        for (auto const& item : items) if (item.id.source == Source::Builtin && item.id.value == value) return item.id;
        return {};
    };
    std::vector<Rule> rules;
    if (Wh_GetIntSetting(L"commandOverridesEnabled")) {
        ScanCommandRows([&](int, auto read, auto) {
            const auto id = lookup(read(L"commandOverrides[%d].item"));
            const auto name = read(L"commandOverrides[%d].name");
            const auto text = Additional::Trim(read(L"commandOverrides[%d].icon"));
            if (id.value.empty()) return;
            if (!text.empty()) {
                const auto found = std::ranges::find(catalog, id.value, &CatalogItem::uid);
                if (found != std::end(catalog))
                    next.icons[found - catalog] = std::make_shared<IconEntry>(text, found->glyph);
            }
            if (!name.empty()) rules.push_back({id, Position::Default, {}, name});
        });
    }
    if (Wh_GetIntSetting(L"placementEnabled")) {
        const auto resolve = [&](std::wstring_view builtIn, std::wstring_view identifier, int row) -> Id {
            const auto value = Additional::Trim(identifier);
            if (value.empty()) return lookup(builtIn);
            if (const auto* found = Additional::Find(additional, value)) return {found->id, Source::Custom};
            Wh_Log(L"Unresolved additional command in placement row %d", row + 1);
            return {};
        };
        ScanCommandRows([&](int i, auto read, auto flag) {
            const auto selected = read(L"placement[%d].item");
            const auto custom = read(L"placement[%d].custom");
            const auto value = read(L"placement[%d].position");
            const auto anchor = read(L"placement[%d].related.item");
            const auto related = read(L"placement[%d].related.custom");
            const bool separator = flag(L"placement[%d].separator");
            const auto id = resolve(selected, custom, i);
            if (id.value.empty()) return;
            const auto mode = value == L"first" ? Position::FirstChild :
                              value == L"last" ? Position::LastChild :
                              value == L"after" ? Position::After :
                              value == L"before" ? Position::Before : Position::Default;
            Id target{};
            if (mode != Position::Default) {
                target = resolve(anchor, related, i);
                if (target.value.empty() && !Additional::Trim(related).empty()) return;
            }
            rules.push_back({id, mode, target, {}, separator});
        });
    }
    return Arrange(items, {}, rules, [](int index, PCWSTR reason) {
        Wh_Log(L"Skipped placement of command %d: %s", index + 1, reason);
    });
}
