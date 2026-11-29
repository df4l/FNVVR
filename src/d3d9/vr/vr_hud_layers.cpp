#include <windows.h>

#include <algorithm>

#include "vr_game_addresses.h"
#include "vr_game_memory.h"
#include "vr_hud_layers.h"
#include "vr_virtual_gamepad.h"

namespace dxvk {

  namespace {

    using TileGetFloatFn = float (__thiscall*)(uintptr_t tile, uint32_t trait);
    using TileGetChildFn = uintptr_t (__thiscall*)(uintptr_t tile, const char* name);
    using TileGetValueFn = uintptr_t (__thiscall*)(uintptr_t tile, uint32_t trait);
    using TileGetTypeFn  = uint32_t  (__thiscall*)(uintptr_t tile);
    using TileSetFloatFn = void (__thiscall*)(uintptr_t tile, int32_t trait, float value, bool propagate);
    using AddUserTraitFn = int32_t (__cdecl*)(const char* name, int32_t id);

    // Bounds of the walk through a group's tiles, far above what the
    // HUD's groups hold
    constexpr uint32_t MaxContentDepth = 16;
    constexpr uint32_t MaxContentTiles = 512;

    /// What yUI adds to the HUD's tile: crosshair, hit marker, hit indicator
    /// and objective markers. They are placed for a flat screen around its
    /// centre, and the head panel shows the whole HUD image.
    constexpr const char* YuiTiles[] = { "JDC", "JHM", "JHI", "JVO" };

    /// Just Loot Menu's list, which UI Organizer adds to the HUD's tile
    constexpr const char* LootListTile = "JLM";

    /// Traits of Just Loot Menu's tile (menus/prefabs/JLM/JLM.xml) its x is
    /// computed from. With justify 1 the list
    /// is centred on the offset's fraction of the screen's width. Its
    /// script sets them from its settings when they change or a game loads.
    constexpr const char* LootListJustifyTrait = "_JLMJustifyX";
    constexpr const char* LootListOffsetTrait  = "_JLMOffsetX";
    constexpr float       LootListCentred      = 1.0f;
    constexpr float       LootListMiddle       = 0.5f;

    /// Traits of Just Loot Menu's tile that pick the icons of its take
    /// and open buttons, gamepad button masks its script sets from its
    /// settings when they change or a game loads. By default A takes and
    /// X opens.
    constexpr const char* LootListTakeButtonTrait = "_JLMButton1";
    constexpr const char* LootListOpenButtonTrait = "_JLMButton2";

    template<typename T>
    T readField(uintptr_t base, uintptr_t offset) {
      return *reinterpret_cast<const T*>(base + offset);
    }

    /// Whether a trait the tile may lack is set: a missing trait
    /// keeps the default, which is \c fallback
    bool traitIsSet(uintptr_t tile, uint32_t trait, bool fallback) {
      uintptr_t value = reinterpret_cast<TileGetValueFn>(VrGame::TileGetValue)(tile, trait);
      return value ? readField<float>(value, 8) != 0.0f : fallback;
    }

    VrTextAlign textAlign(uint32_t justify) {
      switch (justify & VrGame::TileJustifyMask) {
        case VrGame::TileJustifyCentre: return VrTextAlign::Centre;
        case VrGame::TileJustifyRight:  return VrTextAlign::Right;
        default:                        return VrTextAlign::Left;
      }
    }

    /// Adds what a tile and its children draw to \c rect. Positions add
    /// the x and y of the ancestors whose locus is set, as Tile::GetRealX
    /// and GetRealY do; \c origin is that sum for the tile's children.
    void addTileContent(
            uintptr_t         tile,
      const VrVector2&        origin,
            uint32_t          depth,
            uint32_t&         visited,
            VrInterfaceRect&  rect) {
      if (depth > MaxContentDepth || ++visited > MaxContentTiles)
        return;

      // A hidden tile hides its children too
      if (!traitIsSet(tile, VrGame::TileTraitVisible, true))
        return;

      auto getFloat = reinterpret_cast<TileGetFloatFn>(VrGame::TileGetFloat);
      auto getType  = reinterpret_cast<TileGetTypeFn>(readField<uintptr_t>(readField<uintptr_t>(tile, 0), VrGame::TileGetTypeSlot));

      VrVector2 position = {
        origin.x + getFloat(tile, VrGame::TileTraitX),
        origin.y + getFloat(tile, VrGame::TileTraitY) };

      uint32_t type = getType(tile);

      if ((type == VrGame::TileTypeText || type == VrGame::TileTypeImage)
       && traitIsSet(tile, VrGame::TileTraitAlpha, true)) {
        VrVector2 size = {
          getFloat(tile, VrGame::TileTraitWidth),
          getFloat(tile, VrGame::TileTraitHeight) };

        VrTextAlign align = type == VrGame::TileTypeText
          ? textAlign(uint32_t(int32_t(getFloat(tile, VrGame::TileTraitJustify))))
          : VrTextAlign::Left;

        rect = vrUniteRects(rect, vrComputeTextRect(position, size, align));
      }

      VrVector2 childOrigin = getFloat(tile, VrGame::TileTraitLocus) != 0.0f ? position : origin;

      for (uintptr_t entry = readField<uintptr_t>(tile, VrGame::TileChildren); entry; entry = readField<uintptr_t>(entry, 0)) {
        uintptr_t child = readField<uintptr_t>(entry, 8);

        if (child)
          addTileContent(child, childOrigin, depth + 1, visited, rect);
      }
    }

  }


  bool VrHudLayers::initialize() {
    m_available = VrGameMemory::matches(VrGame::HudMessagesStoreSite,
        VrGame::HudMessagesStore, sizeof(VrGame::HudMessagesStore))
      && VrGameMemory::matches(VrGame::HudQuestReminderStoreSite,
        VrGame::HudQuestReminderStore, sizeof(VrGame::HudQuestReminderStore))
      && VrGameMemory::matches(VrGame::HudSubtitlesStoreSite,
        VrGame::HudSubtitlesStore, sizeof(VrGame::HudSubtitlesStore))
      && VrGameMemory::matchesUnlessRewritten(VrGame::TileGetNode,
        VrGame::TileGetNodePrologue, sizeof(VrGame::TileGetNodePrologue))
      && VrGameMemory::matches(VrGame::ObjectSetFlag,
        VrGame::ObjectSetFlagPrologue, sizeof(VrGame::ObjectSetFlagPrologue))
      && VrGameMemory::readable(VrGame::HudMainMenu, sizeof(uintptr_t));

    m_menusFound = m_available
      && VrGameMemory::matches(VrGame::MenuTileReadSite,
        VrGame::MenuTileRead, sizeof(VrGame::MenuTileRead))
      && VrGameMemory::matches(VrGame::InterfaceManagerGetSingleton,
        VrGame::InterfaceManagerGetSingletonBytes, sizeof(VrGame::InterfaceManagerGetSingletonBytes))
      && VrGameMemory::readable(VrGame::MenuTiles, sizeof(uintptr_t))
      && VrGameMemory::readable(VrGame::MenuTileCount, sizeof(uint16_t))
      && VrGameMemory::readable(VrGame::InterfaceManager, sizeof(uintptr_t));

    m_rectsFound = m_available
      && VrGameMemory::matches(VrGame::HudHitPointsStoreSite,
        VrGame::HudHitPointsStore, sizeof(VrGame::HudHitPointsStore))
      && VrGameMemory::matches(VrGame::HudInfoStoreSite,
        VrGame::HudInfoStore, sizeof(VrGame::HudInfoStore))
      && VrGameMemory::matches(VrGame::HudActionPointsStoreSite,
        VrGame::HudActionPointsStore, sizeof(VrGame::HudActionPointsStore))
      && VrGameMemory::matches(VrGame::TileGetFloat,
        VrGame::TileGetFloatPrologue, sizeof(VrGame::TileGetFloatPrologue));

    m_contentFound = m_rectsFound
      && VrGameMemory::matches(VrGame::TileGetValue,
        VrGame::TileGetValuePrologue, sizeof(VrGame::TileGetValuePrologue));

    m_childByNameFound = m_menusFound
      && VrGameMemory::matches(VrGame::TileGetChildByName,
        VrGame::TileGetChildByNamePrologue, sizeof(VrGame::TileGetChildByNamePrologue));

    m_yuiLoaded = m_childByNameFound && GetModuleHandleW(L"yUI.dll");

    m_lootListMovable = m_childByNameFound && m_contentFound
      && VrGameMemory::matches(VrGame::TileSetFloat,
        VrGame::TileSetFloatPrologue, sizeof(VrGame::TileSetFloatPrologue))
      && VrGameMemory::matches(VrGame::AddUserTrait,
        VrGame::AddUserTraitPrologue, sizeof(VrGame::AddUserTraitPrologue));

    return m_available;
  }


  bool VrHudLayers::groupRect(uintptr_t group, VrInterfaceRect& rect) const {
    if (!m_rectsFound)
      return false;

    uintptr_t hud  = readField<uintptr_t>(VrGame::HudMainMenu, 0);
    uintptr_t tile = hud ? readField<uintptr_t>(hud, group) : 0;

    if (!tile)
      return false;

    // The groups are children of the HUD menu's tile, which is at the
    // origin, so their position is relative to the screen
    auto getFloat = reinterpret_cast<TileGetFloatFn>(VrGame::TileGetFloat);
    rect.left   = getFloat(tile, VrGame::TileTraitX);
    rect.top    = getFloat(tile, VrGame::TileTraitY);
    rect.right  = rect.left + getFloat(tile, VrGame::TileTraitWidth);
    rect.bottom = rect.top  + getFloat(tile, VrGame::TileTraitHeight);
    return true;
  }


  bool VrHudLayers::groupShownRect(uintptr_t group, VrInterfaceRect& rect) const {
    if (!m_contentFound || !groupRect(group, rect))
      return false;

    uintptr_t tile = readField<uintptr_t>(readField<uintptr_t>(VrGame::HudMainMenu, 0), group);

    return traitIsSet(tile, VrGame::TileTraitVisible, true)
        && traitIsSet(tile, VrGame::TileTraitAlpha, true);
  }


  bool VrHudLayers::groupContent(uintptr_t group, VrInterfaceRect& rect) const {
    if (!m_contentFound)
      return false;

    uintptr_t hud  = readField<uintptr_t>(VrGame::HudMainMenu, 0);
    uintptr_t tile = hud ? readField<uintptr_t>(hud, group) : 0;

    if (!tile)
      return false;

    // The game changes the tile tree under this lock
    auto lock = reinterpret_cast<LPCRITICAL_SECTION>(VrGame::TileUpdateLock);
    EnterCriticalSection(lock);

    // The group's parent, the HUD menu's tile, is at the origin
    uint32_t visited = 0;
    rect = VrInterfaceRect();
    addTileContent(tile, VrVector2 { 0.0f, 0.0f }, 0, visited, rect);

    LeaveCriticalSection(lock);
    return !rect.isEmpty();
  }


  bool VrHudLayers::lootListContent(VrInterfaceRect& rect) const {
    uintptr_t tile = m_contentFound ? hudChild(LootListTile) : 0;

    if (!tile)
      return false;

    auto lock = reinterpret_cast<LPCRITICAL_SECTION>(VrGame::TileUpdateLock);
    EnterCriticalSection(lock);

    // Its parent, the HUD menu's tile, is at the origin
    uint32_t visited = 0;
    rect = VrInterfaceRect();
    addTileContent(tile, VrVector2 { 0.0f, 0.0f }, 0, visited, rect);

    LeaveCriticalSection(lock);
    return !rect.isEmpty();
  }


  bool VrHudLayers::centreLootList() {
    uintptr_t tile = m_lootListMovable ? hudChild(LootListTile) : 0;

    if (!tile)
      return false;

    auto addTrait = reinterpret_cast<AddUserTraitFn>(VrGame::AddUserTrait);
    auto getFloat = reinterpret_cast<TileGetFloatFn>(VrGame::TileGetFloat);
    auto setFloat = reinterpret_cast<TileSetFloatFn>(VrGame::TileSetFloat);

    int32_t justify = addTrait(LootListJustifyTrait, -1);
    int32_t offset  = addTrait(LootListOffsetTrait, -1);

    if (justify == INT32_MIN || offset == INT32_MIN)
      return false;

    if (getFloat(tile, uint32_t(justify)) == LootListCentred
     && getFloat(tile, uint32_t(offset)) == LootListMiddle)
      return false;

    // Set as the script does (JIP's SetUIFloat): the tile's x follows on
    // the interface's next update
    setFloat(tile, justify, LootListCentred, true);
    setFloat(tile, offset, LootListMiddle, true);
    return true;
  }


  bool VrHudLayers::showLootListButtons(VrHand hand) {
    uintptr_t tile = m_lootListMovable ? hudChild(LootListTile) : 0;

    if (!tile)
      return false;

    auto addTrait = reinterpret_cast<AddUserTraitFn>(VrGame::AddUserTrait);
    auto getFloat = reinterpret_cast<TileGetFloatFn>(VrGame::TileGetFloat);
    auto setFloat = reinterpret_cast<TileSetFloatFn>(VrGame::TileSetFloat);

    int32_t takeTrait = addTrait(LootListTakeButtonTrait, -1);
    int32_t openTrait = addTrait(LootListOpenButtonTrait, -1);

    if (takeTrait == INT32_MIN || openTrait == INT32_MIN)
      return false;

    constexpr float A = float(VrGamepadButton::A);
    constexpr float X = float(VrGamepadButton::X);

    float take = getFloat(tile, uint32_t(takeTrait));
    float open = getFloat(tile, uint32_t(openTrait));

    // Other buttons chosen in its settings are not the controllers' ones
    if (!((take == A && open == X) || (take == X && open == A)))
      return false;

    float handTake = hand == VrHand::Left ? X : A;

    if (take == handTake)
      return false;

    setFloat(tile, takeTrait, handTake, true);
    setFloat(tile, openTrait, take, true);
    return true;
  }


  bool VrHudLayers::isolate(const uintptr_t* keep, size_t count, bool keepLootList) {
    restore();

    if (!m_available)
      return false;

    uintptr_t hud = readField<uintptr_t>(VrGame::HudMainMenu, 0);

    if (!hud)
      return false;

    for (uintptr_t group : VrGame::HudGroups) {
      if (std::find(keep, keep + count, group) == keep + count)
        cullTile(readField<uintptr_t>(hud, group));
    }

    if (m_yuiLoaded) {
      for (uint32_t i = 0; i < std::size(YuiTiles); i++)
        cullTile(hudChild(YuiTiles[i]));
    }

    if (!keepLootList)
      cullTile(hudChild(LootListTile));

    return true;
  }


  bool VrHudLayers::isolateFromMenus(const uintptr_t* keep, size_t count, bool keepLootList) {
    if (!m_menusFound || !isolate(keep, count, keepLootList))
      return false;

    uintptr_t tiles = readField<uintptr_t>(VrGame::MenuTiles, 0);
    uint32_t  menus = readField<uint16_t>(VrGame::MenuTileCount, 0);

    for (uint32_t i = 0; tiles && i < menus; i++) {
      if (i != VrGame::HudMenuId - VrGame::FirstMenuId)
        cullTile(readField<uintptr_t>(tiles, i * sizeof(uintptr_t)));
    }

    uintptr_t interfaceManager = readField<uintptr_t>(VrGame::InterfaceManager, 0);

    if (interfaceManager)
      cullTile(readField<uintptr_t>(interfaceManager, VrGame::InterfaceCursorTile));

    return true;
  }


  bool VrHudLayers::isMenuDrawn() const {
    if (!m_menusFound)
      return false;

    uintptr_t tiles = readField<uintptr_t>(VrGame::MenuTiles, 0);
    uint32_t  menus = readField<uint16_t>(VrGame::MenuTileCount, 0);

    for (uint32_t i = 0; tiles && i < menus; i++) {
      if (i == VrGame::HudMenuId - VrGame::FirstMenuId)
        continue;

      uintptr_t tile = readField<uintptr_t>(tiles, i * sizeof(uintptr_t));
      uintptr_t node = tile ? readField<uintptr_t>(tile, VrGame::TileNode) : 0;

      // A node outside the interface scene graph is not drawn
      if (node && readField<uintptr_t>(node, VrGame::ObjectParent)
       && !(readField<uint32_t>(node, VrGame::ObjectFlags) & VrGame::ObjectFlagAppCulled))
        return true;
    }

    return false;
  }


  uintptr_t VrHudLayers::hudChild(const char* name) const {
    if (!m_childByNameFound)
      return 0;

    uintptr_t tiles   = readField<uintptr_t>(VrGame::MenuTiles, 0);
    uintptr_t hudTile = tiles
      ? readField<uintptr_t>(tiles, (VrGame::HudMenuId - VrGame::FirstMenuId) * sizeof(uintptr_t)) : 0;

    return hudTile ? reinterpret_cast<TileGetChildFn>(VrGame::TileGetChildByName)(hudTile, name) : 0;
  }


  void VrHudLayers::cullTile(uintptr_t tile) {
    uintptr_t node = tile ? readField<uintptr_t>(tile, VrGame::TileNode) : 0;

    if (!node)
      return;

    auto flags = reinterpret_cast<uint32_t*>(node + VrGame::ObjectFlags);

    if (*flags & VrGame::ObjectFlagAppCulled)
      return;

    *flags |= VrGame::ObjectFlagAppCulled;
    m_culledFlags.push_back(flags);
  }


  void VrHudLayers::restore() {
    for (uint32_t* flags : m_culledFlags)
      *flags &= ~VrGame::ObjectFlagAppCulled;

    m_culledFlags.clear();
  }

}
