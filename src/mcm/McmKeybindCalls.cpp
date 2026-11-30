#include "McmStore.h"

#ifndef ENABLE_FALLOUT_VR
#include "McmHost.h"
#endif

namespace mods_config::mcm
{
    /**
     * Asks MCM what holds a key, through its calls in the hidden movie on flat. In VR no key is picked, so none is asked.
     */
    std::optional<KeyHolder> keyHolder(const model::HotkeyKey key)
    {
#ifdef ENABLE_FALLOUT_VR
        (void)key;
        return std::nullopt;
#else
        return McmHost::get().getKeybind(key);
#endif
    }
}
