/*
 * aleks_shortcut_hud.c -- on-screen badges for the Quick Items and the X item.
 *
 * WHY THIS EXISTS.  Quick Item 1/2 and the X item ring are bound in the
 * companion and then fired blind: nothing on the game screen says which item
 * is on which button, so the player has to open the companion to remember
 * what they set up.  The final TMC build solved the same problem with a HUD
 * cell per slot (SETTINGS -> DISPLAY -> SHORTCUT HUD); this is that idea with
 * Zelda3's own data.
 *
 * WHY IT IS NOT IN THE ENGINE'S HUD.  TMC drew into the GBA HUD's own VRAM
 * and had to borrow gfx slots to do it.  Here the port already has a final
 * overlay stage on the backbuffer (the achievement toast), with the item art
 * sitting in the companion's icon atlas as an ordinary static texture.  So
 * the badges are composited in output pixels instead of touching the SNES
 * HUD, Hud_Rebuild, or any VRAM the game owns -- nothing the engine draws
 * changes, which is the whole reason this is a low-risk feature.
 *
 * It draws nothing at all when the player has bound nothing, or does not own
 * the item that is bound: an empty badge would be worse than no badge.
 */
#include "aleks_shortcut_hud.h"

#ifdef __SWITCH__
#include <SDL.h>
#include <string.h>

#include "types.h"
#include "config.h"
#include "second_screen.h"
#include "ss_sheets.h"      /* kSS_ItemCell / kSS_ItemMaxLevel / SS_ICON_COLS */

/* The companion owns the icon atlas and the physical button names; the
 * overlay font is the toast's (one 5x7 stroke font for the whole overlay
 * stage, not two). */
SDL_Texture *SecondScreenSDL_GetIconTexture(void);
const char *SS_ShortcutChoiceLabel(int choice);
void AleksOverlay_Text(void *renderer, const char *s, int x, int y, int px);

#define ICON_CELL_PX 16

/* One badge: a grid slot (1..20) and the label of the control that fires it. */
typedef struct Badge {
  int slot;
  const char *label;
} Badge;

/* The owned level of a grid slot, which is what picks the icon: a bow at
 * level 2 is a different cell than a bow at level 1.  Bottles are the one
 * special case the companion also special-cases -- slot 16 holds four
 * independent bottles -- so the badge shows the first non-empty one. */
static int slot_icon_cell(const uint8 *sram, int slot) {
  int i = slot - 1;
  int lv;
  if (slot < 1 || slot > 20) return -1;
  if (i == 15) {
    int b;
    lv = 0;
    for (b = 0; b < 4; b++)
      if (sram[0x5C + b] > 0) { lv = sram[0x5C + b]; break; }
  } else {
    lv = sram[0x40 + i];
  }
  if (lv <= 0) return -1;                      /* not owned: no badge */
  if (lv > kSS_ItemMaxLevel[i]) lv = kSS_ItemMaxLevel[i];
  return kSS_ItemCell[i][lv];
}

void AleksShortcutHud_Draw(void *rr, int game_x, int game_y,
                           int game_w, int game_h) {
  SDL_Renderer *r = (SDL_Renderer *)rr;
  SDL_Texture *icons;
  uint8 sram[0x80];
  Badge badges[3];
  int n = 0, i, px, cell, pad, x, y, label_h;
  int mode = g_config.aleks_shortcut_hud;

  if (!r || mode == kShortcutHud_Off) return;
  if (game_w <= 0 || game_h <= 0) return;
  icons = SecondScreenSDL_GetIconTexture();
  if (!icons) return;                          /* companion never came up */

  SS_ReadSram(sram, sizeof sram);

  for (i = 0; i < 2; i++) {
    int slot = g_config.aleks_quick_item_slot[i];
    int choice = g_config.aleks_quick_item_button[i];
    if (slot < 1 || slot > 20 || choice <= 0) continue;
    if (slot_icon_cell(sram, slot) < 0) continue;
    badges[n].slot = slot;
    badges[n].label = SS_ShortcutChoiceLabel(choice);
    n++;
  }
  /* The X item is only reachable when the ring put it there, and the ring
   * only works with ItemSwitchLR on.  SS_GetEquippedSlotX already gates on
   * that feature and reverses hud_inventory_order, so the engine's own answer
   * (0 = nothing on X) is the gate rather than a second guess at the config. */
  if (g_config.aleks_x_item_ring) {
    int slot = SS_GetEquippedSlotX();
    if (slot >= 1 && slot <= 20 && slot_icon_cell(sram, slot) >= 0) {
      badges[n].slot = slot;
      badges[n].label = "X";
      n++;
    }
  }
  if (n == 0) return;

  /* Sized off the game rect, not the screen: in DUAL the gameplay half is
   * much smaller and a screen-sized badge would cover Link. */
  px = game_h >= 600 ? 2 : 1;                  /* stroke for the label */
  cell = game_h / 12;
  if (cell < 18) cell = 18;
  if (cell > 48) cell = 48;
  pad = cell / 5;
  label_h = (mode == kShortcutHud_Full) ? 9 * px : 0;

  x = game_x + pad;
  y = game_y + game_h - pad - cell - label_h;

  for (i = 0; i < n; i++) {
    int c = slot_icon_cell(sram, badges[i].slot);
    SDL_Rect src = { (c % SS_ICON_COLS) * ICON_CELL_PX,
                     (c / SS_ICON_COLS) * ICON_CELL_PX,
                     ICON_CELL_PX, ICON_CELL_PX };
    SDL_Rect dst = { x, y, cell, cell };

    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 12, 14, 20, 190);
    SDL_RenderFillRect(r, &dst);
    SDL_SetRenderDrawColor(r, 212, 175, 55, 220);
    SDL_RenderDrawRect(r, &dst);
    SDL_RenderCopy(r, icons, &src, &dst);

    if (mode == kShortcutHud_Full && badges[i].label) {
      /* Centred under the badge, in the same gold as its border. */
      int tw = 6 * px * (int)strlen(badges[i].label);
      SDL_SetRenderDrawColor(r, 212, 175, 55, 235);
      AleksOverlay_Text(r, badges[i].label, x + (cell - tw) / 2,
                        y + cell + px, px);
    }
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
    x += cell + pad;
  }
}

#else   /* the HUD is a Switch overlay; inert elsewhere */
void AleksShortcutHud_Draw(void *rr, int game_x, int game_y,
                           int game_w, int game_h) {
  (void)rr; (void)game_x; (void)game_y; (void)game_w; (void)game_h;
}
#endif
