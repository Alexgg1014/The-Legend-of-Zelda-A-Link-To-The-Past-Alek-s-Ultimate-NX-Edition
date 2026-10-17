#ifndef ALEKS_SHORTCUT_HUD_H_
#define ALEKS_SHORTCUT_HUD_H_

/*
 * The on-screen badges for the Quick Items and the X item.
 *
 * Drawn at the SAME final overlay stage as the achievement toast
 * (aleks_compositor.c, after gameplay + companion + modal are composed and no
 * render target is bound), so there is one call site instead of one per
 * display mode.
 *
 * game_{x,y,w,h} is the rectangle the gameplay frame landed in, in real
 * output pixels, because this is gameplay information and belongs over the
 * game rather than over the whole screen.  FLIP is skipped by the caller: its
 * layout rects are canvas coordinates that still go through a 270-degree
 * rotation, and placing a badge with those numbers would put it somewhere the
 * player is not looking.
 */
void AleksShortcutHud_Draw(void *renderer, int game_x, int game_y,
                           int game_w, int game_h);

enum {
  kShortcutHud_Off = 0,
  kShortcutHud_Icons = 1,   /* the item icon alone */
  kShortcutHud_Full = 2,    /* icon plus the button that fires it */
};

#endif  /* ALEKS_SHORTCUT_HUD_H_ */
