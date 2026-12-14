#pragma once

namespace ck::game::dialogs {
void last_choice_index(int option_index);
int last_choice_index();

int init_ui();
void set_reply(const char* text);
void add_option(const char* text, int reaction);
int go();
void exit();
void close_ui();
} // namespace ck::game::dialogs
