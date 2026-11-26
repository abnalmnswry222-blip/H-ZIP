#pragma once

#include "../core/AppSettings.hpp"

namespace hzip::shell {

class ShellIntegration {
public:
    static bool isContextMenuInstalled();
    static bool installContextMenu(UiLanguage lang);
    static bool uninstallContextMenu();

    static bool areFileAssociationsInstalled();
    static bool installFileAssociations();
    static bool uninstallFileAssociations();
};

} // namespace hzip::shell
