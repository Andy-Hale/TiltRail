// Lists to pick from with the ball. Each item owns a stretch of the LED strip. The ball over it
// shows the item on the display; holding it there for three seconds picks it.
#pragma once
#include "screens.h"

const uint32_t PICK_MS = 3000;                // long enough to read the item first
const uint32_t FIRST_PICK_EXTRA_MS = 1200;    // more time for an item the ball already lies on when the list opens
const uint32_t COME_BACK_MS = 700;            // an item left for less than this carries on where it was
const int MAX_ITEMS = 6;                      // with more, the stretches get too short to hold the ball on

struct {
  int hover;                                  // the item under the ball, -1 = none
  uint32_t since;                             // when the ball came to it
  bool fresh;                                 // the list has just opened
  uint32_t graceUntil;                        // the extra time, 0 = over
  float startPos;                             // (it also ends when the ball leaves here)
  int leftItem;                               // the item the ball left a moment ago, -1 = none
  uint32_t leftMs, leftUntil;                 // how long it had been there, and until when that counts
} listState;

// Start from the beginning: for a list that takes another one's place on the same screen.
void restartList() {
  listState = {};
  listState.hover = listState.leftItem = -1;
  listState.fresh = true;
}
int hoveredItem() { return listState.hover; }

struct LedRange { int first, last; };
LedRange itemLeds(int item, int count) {
  float width = (float)NUM_LEDS / count;
  return {(int)(item * width), item == count - 1 ? LAST_LED : (int)((item + 1) * width) - 1};
}

// The item under the ball. The next item takes over only when the ball is 0.8 LEDs past the
// border, so a ball that rests on a border doesn't flicker between two items.
int itemUnderBall(int current, int count) {
  if (!present) return -1;
  int item = 0;
  while (item + 1 < count && menuPos >= itemLeds(item + 1, count).first - 0.5f) item++;
  if (current < 0 || abs(item - current) != 1) return item;
  float border = itemLeds(max(item, current), count).first - 0.5f;
  return fabsf(menuPos - border) < 0.8f ? current : item;
}

// Follows the ball over the list. True when it has come to another item.
bool updateHover(uint32_t now, int count) {
  auto& s = listState;
  if (s.fresh) {
    s.fresh = false;
    if (present) {
      s.graceUntil = now + FIRST_PICK_EXTRA_MS;
      s.startPos = menuPos;
    }
  }
  int before = s.hover, item = itemUnderBall(before, count);
  if (item != before) {
    uint32_t stayed = before >= 0 && !s.graceUntil ? now - s.since : 0;
    bool cameBack = item >= 0 && item == s.leftItem && now <= s.leftUntil;
    s.hover = item;
    s.since = cameBack ? now - s.leftMs : now;
    if (before >= 0) s.graceUntil = 0;
    if (item < 0 || cameBack) {
      s.leftItem = -1;
    } else if (stayed >= 200) {
      s.leftItem = before;
      s.leftMs = stayed;
      s.leftUntil = now + COME_BACK_MS;
    }
    if (item >= 0) cue(CUE_HOVER, 0.84f + 0.045f * item);
  }
  if (s.graceUntil) {
    if (!present || fabsf(menuPos - s.startPos) > 1.0f) {
      s.graceUntil = 0;
      s.since = now;
    } else if (now >= s.graceUntil) {
      s.since = s.graceUntil;
      s.graceUntil = 0;
    }
  }
  return item != before;
}

// `share`: how far the hovered item is toward being picked, 0 to 1.
void drawListLeds(int count, float share) {
  strip.clear();
  for (int item = 0; item < count; item++) {
    LedRange leds = itemLeds(item, count);
    uint16_t hue = item * 54613UL / max(count - 1, 1);
    uint8_t level = item == listState.hover ? (uint8_t)(170 + 85 * min(share, 1.0f)) : 80;
    fillLeds(leds.first, leds.last, strip.gamma32(strip.ColorHSV(hue, 255, level)));
  }
  strip.show();
}

// Cuts a text at a letter and ends it in ".." if it is wider than `width` dots.
void shorten(char* text, int width) {
  for (int n = strlen(text) - 1; n > 0 && oled.getStrWidth(text) > width; n--) strcpy(text + n, "..");
}

typedef void (*DrawIcon)(int item, int x, int y);    // up to 19 x 11 dots, x and y are the top left corner
typedef const char* (*DescribeItem)(int item);       // a line about the item, in place of the list's title

void drawList(const char* title, const char* const* items, int count, float share, DrawIcon icon, DescribeItem describe) {
  int item = listState.hover;
  oled.clearBuffer();
  const char* top = item >= 0 && describe ? describe(item) : "";
  if (!top[0]) top = title;
  oled.setFont(FONT_TEXT);
  if (oled.getStrWidth(top) > 126) oled.setFont(FONT_SMALL);
  drawCentered(top, 10);

  if (item < 0) {
    drawCentered("place the ball", 34, FONT_TITLE);
    oled.sendBuffer();
    return;
  }
  int iconWidth = icon ? 23 : 0;
  setFontToFit(items[item], 126 - iconWidth);
  int x = max((128 - iconWidth - oled.getStrWidth(items[item])) / 2, 0);
  if (icon) icon(item, x, 23);
  oled.drawStr(x + iconWidth, 34, items[item]);

  // The items to its left and right, in small letters. A long name can use what a short one leaves free.
  char left[28] = "", right[28] = "";
  if (item > 0) snprintf(left, sizeof left - 2, "%s", items[item - 1]);
  if (item < count - 1) snprintf(right, sizeof right - 2, "%s", items[item + 1]);
  oled.setFont(FONT_SMALL);
  int leftRoom = max(116 - oled.getStrWidth(right), 58), rightRoom = max(116 - oled.getStrWidth(left), 58);
  shorten(left, leftRoom);
  shorten(right, rightRoom);
  if (left[0]) oled.drawStr(2, 50, left);
  if (right[0]) oled.drawStr(126 - oled.getStrWidth(right), 50, right);
  if (share > 0.05f) drawProgressBar(56, share);
  oled.sendBuffer();
}

// Shows the list and follows the ball. Returns the number of the item that was picked, or -1.
int listMenu(uint32_t now, const char* title, const char* const* items, int count,
             DrawIcon icon = nullptr, DescribeItem describe = nullptr) {
  bool changed = updateHover(now, count);
  bool counting = listState.hover >= 0 && present && !listState.graceUntil;
  float share = counting ? (float)(now - listState.since) / PICK_MS : 0;

  static uint32_t lastFrame = 0, lastText = 0;
  if (every(25, lastFrame, now)) drawListLeds(count, share);
  if (changed) lastText = now - 120;
  if (every(120, lastText, now)) drawList(title, items, count, share, icon, describe);

  if (share < 1.0f) return -1;
  int picked = listState.hover;
  cue(CUE_SELECT);
  restartList();
  return picked;
}

// The same for an array of items, which is counted by the compiler.
template <int COUNT>
int listMenu(uint32_t now, const char* title, const char* const (&items)[COUNT],
             DrawIcon icon = nullptr, DescribeItem describe = nullptr) {
  static_assert(COUNT <= MAX_ITEMS, "a list can have up to 6 items");
  return listMenu(now, title, items, COUNT, icon, describe);
}

// A longer list, in pages: four items and "More", and on the last page up to five items.
struct LongList {
  int page = 0;
  int count = 0;

  bool isLastPage() const { return count - 4 * page <= MAX_ITEMS - 1; }

  // Which item is in this place of the page? -1 for "More" and "< Back".
  int itemAt(int place) const {
    int shown = isLastPage() ? count - 4 * page : 4;
    return place < shown ? 4 * page + place : -1;
  }

  // Returns the item that was picked, BACK, or -1. The titles are for the first page and the others.
  static const int BACK = -2;
  int pick(uint32_t now, const char* title, const char* moreTitle, const char* more, const char* const* names, int size,
           DrawIcon icon = nullptr, DescribeItem describe = nullptr) {
    count = size;
    const char* items[MAX_ITEMS];
    int places = 0;
    while (itemAt(places) >= 0) {
      items[places] = names[itemAt(places)];
      places++;
    }
    if (!isLastPage()) items[places++] = more;
    items[places++] = "< Back";

    int place = listMenu(now, page ? moreTitle : title, items, places, icon, describe);
    if (place < 0) return -1;
    if (itemAt(place) >= 0) return itemAt(place);
    if (place == places - 1 && page == 0) return BACK;
    page += place == places - 1 ? -1 : 1;
    restartList();
    return -1;
  }
};
