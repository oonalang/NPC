
// ================================================================================
// Release channel: t.me/ImGui_Source_FIXNEY (ImGui Source)
// Second channel: t.me/il2cpp_src (shit src 🧨)
// Telegram bot: t.me/imguisource_bot
// ================================================================================

#pragma once
#include "core/texture.h"

// Pictures for the skin changer: the skin renders and the plain weapons from assets/ (each loaded the
// first time it is shown) and the small weapon silhouettes for the weapon list, compiled in from data/weapons.
namespace weapon_art
{
    void load();
    // `skin` indexes skin_catalog::skins; -1 is the weapon without a skin.
    const texture& skin(int weapon, int skin);

    // 20 px tall, drawn 1:1.
    const texture& silhouette(int weapon);
}
