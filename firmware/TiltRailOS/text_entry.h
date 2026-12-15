#pragma once

// ---- text entry (v8.0.0): pick a group of letters, then the letter ----
// It used to be one bar of 40 symbols, about 1 LED each: far narrower than the ball.
// Two menus of 8 items give every choice more than 5 LEDs.

// ============================================================================
// TYPING A NAME OR A TAG (v9.2.0: lists of at most 6 items, with the menus' own timing)
// ============================================================================
// Two list menus: pick a group of up to 5 letters, then the letter. The groups are on two
// pages ("More"), so no list has more than 6 items:
//   name:  ABCDE · FGHIJ · KLMNO · PQRST · More · DONE     UVWXY · Z0123 · 45678 · 9 - space · DELETE · < Back
//   tag:   ABCDE · FGHIJ · KLMNO · PQRST · More · DONE     UVWXY · Z · DELETE · < Back
// Before v9.2.0 the lists had up to 8 items and picked after 1.0 s, and the letters list
// carried on the dwell of the group just picked. Andy found it "wildly difficult": it
// picked a group, and then that group's first letter, before he could move the ball away.
// Now every list starts fresh (listReset: the pause on entry, then the full MENU_DWELL_MS).
namespace textEntry {
  const char* const NAME_P1[6] = {"ABCDE", "FGHIJ", "KLMNO", "PQRST", "More", "DONE"};
  const char* const NAME_P2[6] = {"UVWXY", "Z0123", "45678", "9 - space", "DELETE", "< Back"};
  const char* const TAG_P1[6]  = {"ABCDE", "FGHIJ", "KLMNO", "PQRST", "More", "DONE"};
  const char* const TAG_P2[4]  = {"UVWXY", "Z", "DELETE", "< Back"};
  char buf[16]; int len; uint8_t page; const char* grp; bool forTag = false;   // grp: the letters of the open group, or nullptr
  char itemBuf[6][8]; const char* itemPtr[6]; char title[26];
  const char* groupChars(const char* item) { return !strcmp(item, "9 - space") ? "9- " : item; }
  void enter() { buf[0] = 0; len = 0; page = 0; grp = nullptr; forTag = scoreSync::tagEntry; scoreSync::tagEntry = false; }
  void add(char c) { if (len < (forTag ? 3 : 15)) { buf[len++] = c; buf[len] = 0; } }
  void tick(uint32_t now) {
    snprintf(title, sizeof title, forTag ? "tag: %s_" : "name: %s_", buf);
    if (!grp) {
      const char* const* items = page ? (forTag ? TAG_P2 : NAME_P2) : (forTag ? TAG_P1 : NAME_P1);
      int pick = listMenu(now, title, items, page ? (forTag ? 4 : 6) : 6);
      if (pick < 0) return;
      const char* w = items[pick];
      if (!strcmp(w, "DONE")) {
        if (forTag) { if (len == 3) scoreSync::setTag(buf); else scoreSync::wantOn = false; goScreen(SCR_SYNC); return; }
        if (len) { strncpy(settings.name, buf, sizeof(settings.name) - 1); settings.name[15] = 0; saveSettings(); }
        goScreen(SCR_DEVICE);
      }
      else if (!strcmp(w, "More")) { page = 1; restartList(); }
      else if (!strcmp(w, "< Back")) { page = 0; restartList(); }
      else if (!strcmp(w, "DELETE")) { if (len) buf[--len] = 0; restartList(); }
      else {
        const char* cs = groupChars(w);
        int n = strlen(cs);
        if (n == 1) { add(cs[0]); page = 0; restartList(); return; }               // a group of one letter (Z)
        for (int i = 0; i < n; i++) {
          if (cs[i] == ' ') strcpy(itemBuf[i], "space"); else { itemBuf[i][0] = cs[i]; itemBuf[i][1] = 0; }
          itemPtr[i] = itemBuf[i];
        }
        strcpy(itemBuf[n], "< back"); itemPtr[n] = itemBuf[n];
        grp = cs; restartList();
      }
    } else {
      int n = strlen(grp);
      int pick = listMenu(now, title, itemPtr, n + 1);
      if (pick >= 0) { if (pick < n) add(grp[pick]); grp = nullptr; page = 0; restartList(); }
    }
  }
}
