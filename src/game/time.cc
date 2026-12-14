#include "game/time.h"

namespace ck::game::time {
int year() {
  int year = 0;
  fallout::gameTimeGetDate(nullptr, nullptr, &year);

  return year;
}

int day() {
  int day = 0;
  fallout::gameTimeGetDate(nullptr, &day, nullptr);

  return day;
}

int month() {
  int month = 0;
  fallout::gameTimeGetDate(&month, nullptr, nullptr);

  return month;
}

int hour() {
  return fallout::gameTimeGetHour();
}

int time() {
  return fallout::gameTimeGetTime();
}
}
