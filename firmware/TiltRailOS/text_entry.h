// Typing with the ball: pick a group of letters, then the letter.
#pragma once
#include "list_menu.h"

namespace textEntry {
  // "More" and "< Back" change the page.
  const char* const FIRST_PAGE[6]   = {"ABCDE", "FGHIJ", "KLMNO", "PQRST", "More", "DONE"};
  const char* const SECOND_PAGE[6]  = {"UVWXY", "Z0123", "45678", "9 - space", "DELETE", "< Back"};
  const char* const LETTERS_ONLY[4] = {"UVWXY", "Z", "DELETE", "< Back"};

  const char* label;
  char text[16];
  int maxLength;
  bool lettersOnly;
  void (*onDone)(const char* text);

  bool secondPage;
  const char* group;                          // the letters to choose from, nullptr = no group picked yet

  void add(char c) {
    int length = strlen(text);
    if (length >= maxLength) return;
    text[length] = c;
    text[length + 1] = 0;
  }
  void openGroups() {
    group = nullptr;
    secondPage = false;
    restartList();
  }

  void pickGroup(uint32_t now, const char* title) {
    const char* const* items = !secondPage ? FIRST_PAGE : lettersOnly ? LETTERS_ONLY : SECOND_PAGE;
    int item = listMenu(now, title, items, secondPage && lettersOnly ? 4 : 6);
    if (item < 0) return;
    const char* picked = items[item];

    if (!strcmp(picked, "DONE")) onDone(text);
    else if (!strcmp(picked, "More")) secondPage = true;
    else if (!strcmp(picked, "< Back")) secondPage = false;
    else if (!strcmp(picked, "DELETE")) text[max((int)strlen(text) - 1, 0)] = 0;
    else if (!strcmp(picked, "9 - space")) group = "9- ";
    else if (picked[1]) group = picked;
    else {                                    // a group of one letter
      add(picked[0]);
      openGroups();
    }
  }

  void pickLetter(uint32_t now, const char* title) {
    char names[MAX_ITEMS][8];
    const char* items[MAX_ITEMS];
    int count = strlen(group);
    for (int i = 0; i <= count; i++) {
      if (i == count) strcpy(names[i], "< back");
      else if (group[i] == ' ') strcpy(names[i], "space");
      else snprintf(names[i], sizeof names[i], "%c", group[i]);
      items[i] = names[i];
    }
    int item = listMenu(now, title, items, count + 1);
    if (item < 0) return;
    if (item < count) add(group[item]);
    openGroups();
  }

  void tick(uint32_t now) {
    char title[26];
    snprintf(title, sizeof title, "%s: %s_", label, text);
    if (group) pickLetter(now, title);
    else pickGroup(now, title);
  }
}

const Screen TEXT_ENTRY = {"name entry", nullptr, textEntry::tick};

// Asks for a text of up to 15 letters. `done` gets it, and opens the next screen.
void askForText(const char* label, int maxLength, bool lettersOnly, void (*done)(const char* text)) {
  textEntry::label = label;
  textEntry::text[0] = 0;
  textEntry::maxLength = maxLength;
  textEntry::lettersOnly = lettersOnly;
  textEntry::onDone = done;
  textEntry::openGroups();
  goScreen(TEXT_ENTRY);
}
