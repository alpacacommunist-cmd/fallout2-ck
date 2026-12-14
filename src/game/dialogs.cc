#include "system/encoding.h"
#include "game/dialogs.h"
#include "fallout2-ce/game_dialog.h"

namespace {
int _last_dialog_choice = -1;
fallout::Program _dummy_program;

fallout::Program* dummy_program() {
  return &_dummy_program;
}
} // namespace

namespace ck::game::dialogs {
void last_choice_index(int option_index) {
  _last_dialog_choice = option_index;
}

int last_choice_index() {
  return _last_dialog_choice;
}

int init_ui() {
  return fallout::_gdialogInitFromScript(fallout::HeadFrmId(), fallout::HeadFidget(0));
}

void set_reply(const char* text) {
  std::string converted = ck::system::encoding::utf8_to_cp1251(std::string_view(text));
  fallout::gameDialogSetTextReply(dummy_program(), -4, converted.c_str());
}

void add_option(const char* text, int reaction) {
  std::string converted = ck::system::encoding::utf8_to_cp1251(std::string_view(text));
  // proc=0 — no int procedures
  fallout::gameDialogAddTextOptionWithProc(-4, converted.c_str(), 0, reaction);
}

int go() {
  fallout::_gdialogGo();
  return _last_dialog_choice;
}

void exit() {
  fallout::gameDialogExit();
}

void close_ui() {
  fallout::_gdialogExitFromScript();
}
} // namespace ck::game::dialogs

