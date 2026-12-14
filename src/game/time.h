#pragma once

namespace fallout {
unsigned int gameTimeGetTime();
void gameTimeGetDate(int* monthPtr, int* dayPtr, int* yearPtr);
int gameTimeGetHour();
} // namespace fallout

namespace ck::game::time {
int year();
int day();
int month();
int hour();
int time();
} // namespace ck::game
