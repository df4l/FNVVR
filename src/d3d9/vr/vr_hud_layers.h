#pragma once

#include <cstdint>
#include <vector>

#include "vr_hand_hud.h"

namespace dxvk {

  /**
   * \brief Hides HUD element groups from one interface pass
   *
   * The game's HUD is a tree of tiles, one group per element (health and
   * compass, messages, objectives, ...), and the interface is drawn in a
   * single pass. Drawing one element on its own is done the way the game
   * hides menus from that pass: the app-culled flag of the other groups'
   * nodes is set for the pass and cleared afterwards. Groups that were
   * already culled are left alone. See findings/hud.md.
   *
   * Only used on the game's main thread, around the interface pass.
   */
  class VrHudLayers {

  public:

    /**
     * \brief Checks that the executable is the supported version
     * \returns \c false if the HUD layout is not the expected one
     */
    bool initialize();

    /**
     * \brief Culls every HUD group except the given ones
     *
     * Just Loot Menu's list, which is not a HUD group, is culled too
     * unless \c keepLootList is set.
     *
     * \param [in] keep HUDMainMenu fields of the groups to keep visible
     * \param [in] count Number of entries in \c keep
     * \param [in] keepLootList Whether to keep Just Loot Menu's list
     * \returns \c false if the HUD does not exist, nothing is culled then
     */
    bool isolate(const uintptr_t* keep, size_t count, bool keepLootList);

    /**
     * \brief Culls every menu, the cursor and every HUD group except the given ones
     *
     * Draws HUD elements that the game keeps showing while a menu is
     * open, such as the messages during a dialogue, without the menu.
     *
     * \param [in] keep HUDMainMenu fields of the groups to keep visible
     * \param [in] count Number of entries in \c keep
     * \param [in] keepLootList See \ref isolate
     * \returns \c false if the menus or the HUD were not found, nothing is culled then
     */
    bool isolateFromMenus(const uintptr_t* keep, size_t count, bool keepLootList);

    /**
     * \brief Checks whether isolateFromMenus can find the menus
     */
    bool menusFound() const {
      return m_menusFound;
    }

    /**
     * \brief Checks whether groupRect can read the HUD groups' rectangles
     */
    bool rectsFound() const {
      return m_rectsFound;
    }

    /**
     * \brief Checks whether groupContent can measure what the groups draw
     */
    bool contentFound() const {
      return m_contentFound;
    }

    /**
     * \brief Reads where a HUD group is laid out
     *
     * \param [in] group HUDMainMenu field of the group
     * \param [out] rect The group's rectangle, in interface units
     * \returns \c false if the HUD or the group does not exist
     */
    bool groupRect(uintptr_t group, VrInterfaceRect& rect) const;

    /**
     * \brief Reads where a HUD group is laid out, if it is shown
     *
     * For groups that groupContent cannot measure, such as a model: the
     * group must be visible and not faded out.
     *
     * \param [in] group HUDMainMenu field of the group
     * \param [out] rect The group's rectangle, in interface units
     * \returns \c false if the group does not exist, is hidden or cannot be checked
     */
    bool groupShownRect(uintptr_t group, VrInterfaceRect& rect) const;

    /**
     * \brief Measures what a HUD group draws
     *
     * Covers the group's visible texts and images, as the game laid them
     * out for the last frame: a text's rectangle is the size the game
     * stored for it, so a text longer or taller than its group's
     * rectangle is covered whole. See findings/hud.md §15.
     *
     * \param [in] group HUDMainMenu field of the group
     * \param [out] rect What the group draws, in interface units
     * \returns \c false if the group does not exist or draws nothing
     */
    bool groupContent(uintptr_t group, VrInterfaceRect& rect) const;

    /**
     * \brief Measures what Just Loot Menu's list draws
     *
     * Just Loot Menu (a script mod) adds its list to the HUD's tile
     * through UI Organizer, and shows it while the player points at a
     * container or a corpse. Measured as groupContent does.
     *
     * \param [out] rect What the list draws, in interface units
     * \returns \c false if the list does not exist or is hidden
     */
    bool lootListContent(VrInterfaceRect& rect) const;

    /**
     * \brief Centres Just Loot Menu's list on the screen
     *
     * The list is placed by its settings for a flat screen, by default
     * from 60% of its width to the right. The interface is laid out 4:3
     * in VR, narrower than a 16:9 screen, so the list's right part is
     * drawn past the HUD image's edge and is missing from what the prompt
     * panel shows. Its tile's own placement traits are set as its script
     * does; the list is on the hand, its place on the screen is not seen.
     *
     * \returns \c true if the list was moved, \c false if it was already
     *    centred or the list does not exist
     */
    bool centreLootList();

    /**
     * \brief Shows the controller buttons that take and open in Just Loot Menu's list
     *
     * The list shows its gamepad buttons, A to take and X to open by
     * default. At the left hand, the left hand's X takes and the right
     * hand's A opens (see VrActionFilter), so the two icons are swapped;
     * at the right hand they are the default ones again. Other buttons
     * chosen in the list's settings are left as they are. Set as
     * \ref centreLootList sets its traits.
     *
     * \param [in] hand Hand the list is at
     * \returns \c true if the icons were changed
     */
    bool showLootListButtons(VrHand hand);

    /**
     * \brief Checks whether the interface pass draws a menu other than the HUD
     *
     * Valid once the game culled the menus for the pass. While the Pip-Boy
     * is open, the game culls the menus drawn on its screen, so only the
     * ones drawn over it, such as message boxes, are left.
     */
    bool isMenuDrawn() const;

    /**
     * \brief Clears the flags set by the last isolate call
     */
    void restore();

  private:

    bool                    m_available = false;
    bool                    m_menusFound = false;
    bool                    m_rectsFound = false;
    bool                    m_contentFound = false;
    bool                    m_childByNameFound = false;
    bool                    m_yuiLoaded = false;
    bool                    m_lootListMovable = false;
    std::vector<uint32_t*>  m_culledFlags;

    uintptr_t hudChild(const char* name) const;

    void cullTile(uintptr_t tile);

  };

}
