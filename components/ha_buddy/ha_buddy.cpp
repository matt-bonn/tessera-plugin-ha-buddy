#include "ha_buddy.h"
#include <algorithm>
#include <cstring>
#include <string>

namespace esphome::ha_buddy {

using tessera::CardColor;
using tessera::Font;
using tessera::Tone;
namespace ui = tessera::ui;

struct FaceParts {
  lv_obj_t *eye_l{}, *eye_r{}, *pupil_l{}, *pupil_r{}, *lid_l{}, *lid_r{};
  lv_obj_t *brow_l{}, *brow_r{}, *mouth{}, *mouth_inner{}, *status_lbl{};
  int cx = 0, cy = 0, eye_dx = 0, eye_y = 0, eye_r_norm = 0, eye_r_big = 0, mouth_y = 0, mouth_w = 0;

  void build(lv_obj_t *parent, int w, int h, bool show_label) {
    const int label_h = show_label ? ui::line_height(Font::BODY) + ui::px(4) : 0;
    const int face_h = std::max(ui::px(40), h - label_h);
    const int d = std::min(w, face_h);

    cx = w / 2;
    cy = face_h / 2;
    eye_dx = d * 22 / 100;
    eye_y = cy - d * 10 / 100;
    eye_r_norm = std::max(ui::px(5), d * 10 / 100);
    eye_r_big = std::max(ui::px(7), d * 13 / 100);
    mouth_y = cy + d * 20 / 100;
    mouth_w = std::max(ui::px(16), d * 26 / 100);

    eye_l = ui::block(parent, theme::ACCENT);
    eye_r = ui::block(parent, theme::ACCENT);
    lv_obj_set_style_radius(eye_l, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_radius(eye_r, LV_RADIUS_CIRCLE, 0);

    pupil_l = ui::block(parent, theme::ON_ACCENT);
    pupil_r = ui::block(parent, theme::ON_ACCENT);
    lv_obj_set_style_radius(pupil_l, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_radius(pupil_r, LV_RADIUS_CIRCLE, 0);

    lid_l = ui::block(parent, theme::ACCENT);
    lid_r = ui::block(parent, theme::ACCENT);
    brow_l = ui::block(parent, theme::ACCENT);
    brow_r = ui::block(parent, theme::ACCENT);
    mouth = ui::block(parent, theme::ACCENT);
    mouth_inner = ui::block(parent, theme::CARD);

    if (show_label) {
      status_lbl = ui::label(parent, Font::BODY, theme::MUTED);
      lv_obj_set_width(status_lbl, w);
      lv_obj_set_style_text_align(status_lbl, LV_TEXT_ALIGN_CENTER, 0);
      lv_obj_set_pos(status_lbl, 0, h - ui::line_height(Font::BODY));
    }
  }
  void paint(const std::string &assist, bool problem, bool blinking, bool petted,
             uint32_t epoch, lv_color_t bg_cutout) {
    Tone tone = problem ? Tone::ALERT : (assist == "listening") ? Tone::GOOD : (assist == "thinking") ? Tone::BUSY : Tone::ACCENT;
    for (lv_obj_t *obj : {eye_l, eye_r, lid_l, lid_r, brow_l, brow_r, mouth}) ui::set_fill(obj, tone, theme::ACCENT);
    lv_obj_set_style_bg_color(mouth_inner, bg_cutout, 0);

    const int r = (assist == "listening" && !problem) ? eye_r_big : eye_r_norm;
    const int lid_w = eye_r_norm * 2 + ui::px(4);
    const int lid_h = std::max(2, ui::px(3));

    if (blinking || (petted && !problem)) {
      for (lv_obj_t *obj : {eye_l, eye_r, pupil_l, pupil_r}) lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
      lv_obj_clear_flag(lid_l, LV_OBJ_FLAG_HIDDEN);
      lv_obj_clear_flag(lid_r, LV_OBJ_FLAG_HIDDEN);
      lv_obj_set_size(lid_l, lid_w, lid_h);
      lv_obj_set_size(lid_r, lid_w, lid_h);
      lv_obj_set_pos(lid_l, cx - eye_dx - lid_w / 2, eye_y - lid_h / 2);
      lv_obj_set_pos(lid_r, cx + eye_dx - lid_w / 2, eye_y - lid_h / 2);
    } else {
      lv_obj_add_flag(lid_l, LV_OBJ_FLAG_HIDDEN);
      lv_obj_add_flag(lid_r, LV_OBJ_FLAG_HIDDEN);
      lv_obj_clear_flag(eye_l, LV_OBJ_FLAG_HIDDEN);
      lv_obj_clear_flag(eye_r, LV_OBJ_FLAG_HIDDEN);
      lv_obj_set_size(eye_l, r * 2, r * 2);
      lv_obj_set_size(eye_r, r * 2, r * 2);
      lv_obj_set_pos(eye_l, cx - eye_dx - r, eye_y - r);
      lv_obj_set_pos(eye_r, cx + eye_dx - r, eye_y - r);

      const int pr = std::max(2, r * 30 / 100);
      lv_obj_clear_flag(pupil_l, LV_OBJ_FLAG_HIDDEN);
      lv_obj_clear_flag(pupil_r, LV_OBJ_FLAG_HIDDEN);
      lv_obj_set_size(pupil_l, pr * 2, pr * 2);
      lv_obj_set_size(pupil_r, pr * 2, pr * 2);
      lv_obj_set_pos(pupil_l, cx - eye_dx - r / 2, eye_y - r / 2);
      lv_obj_set_pos(pupil_r, cx + eye_dx - r / 2, eye_y - r / 2);
    }

    const int brow_w = eye_r_norm * 2, brow_h = std::max(2, ui::px(3)), brow_y = eye_y - eye_r_big - ui::px(6);
    if (problem || assist == "thinking") {
      lv_obj_clear_flag(brow_l, LV_OBJ_FLAG_HIDDEN);
      lv_obj_clear_flag(brow_r, LV_OBJ_FLAG_HIDDEN);
      lv_obj_set_size(brow_l, brow_w, brow_h);
      lv_obj_set_size(brow_r, brow_w, brow_h);
      lv_obj_set_pos(brow_l, cx - eye_dx - brow_w / 2, brow_y + (problem ? 0 : ui::px(2)));
      lv_obj_set_pos(brow_r, cx + eye_dx - brow_w / 2, brow_y + (problem ? 0 : -ui::px(3)));
      ui::rotate(brow_l, problem ? -18 : 0);
      ui::rotate(brow_r, problem ? 18 : -12);
    } else {
      lv_obj_add_flag(brow_l, LV_OBJ_FLAG_HIDDEN);
      lv_obj_add_flag(brow_r, LV_OBJ_FLAG_HIDDEN);
    }

    const int stroke = std::max(2, ui::px(3));
    if (problem) {
      const int mw = mouth_w, mh = std::max(ui::px(8), mouth_w / 2);
      lv_obj_set_style_radius(mouth, LV_RADIUS_CIRCLE, 0);
      lv_obj_set_size(mouth, mw, mh);
      lv_obj_set_pos(mouth, cx - mw / 2, mouth_y);
      lv_obj_clear_flag(mouth_inner, LV_OBJ_FLAG_HIDDEN);
      lv_obj_set_style_radius(mouth_inner, LV_RADIUS_CIRCLE, 0);
      lv_obj_set_size(mouth_inner, mw - stroke * 2, mh);
      lv_obj_set_pos(mouth_inner, cx - (mw - stroke * 2) / 2, mouth_y + stroke);
    } else if (assist == "listening") {
      const int mr = std::max(ui::px(6), mouth_w * 35 / 100);
      lv_obj_set_style_radius(mouth, LV_RADIUS_CIRCLE, 0);
      lv_obj_set_size(mouth, mr * 2, mr * 2);
      lv_obj_set_pos(mouth, cx - mr, mouth_y - mr / 2);
      lv_obj_clear_flag(mouth_inner, LV_OBJ_FLAG_HIDDEN);
      lv_obj_set_style_radius(mouth_inner, LV_RADIUS_CIRCLE, 0);
      lv_obj_set_size(mouth_inner, (mr - stroke) * 2, (mr - stroke) * 2);
      lv_obj_set_pos(mouth_inner, cx - (mr - stroke), mouth_y - mr / 2 + stroke);
    } else if (assist == "thinking") {
      lv_obj_add_flag(mouth_inner, LV_OBJ_FLAG_HIDDEN);
      lv_obj_set_style_radius(mouth, stroke, 0);
      lv_obj_set_size(mouth, mouth_w * 75 / 100, stroke + 1);
      lv_obj_set_pos(mouth, cx - (mouth_w * 75 / 100) / 2, mouth_y);
    } else if (assist == "speaking") {
      lv_obj_add_flag(mouth_inner, LV_OBJ_FLAG_HIDDEN);
      if (epoch % 2 == 0) {
        const int mr = std::max(ui::px(7), mouth_w * 40 / 100);
        lv_obj_set_style_radius(mouth, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_size(mouth, mr * 2, mr * 2);
        lv_obj_set_pos(mouth, cx - mr, mouth_y - mr / 2);
      } else {
        lv_obj_set_style_radius(mouth, stroke, 0);
        lv_obj_set_size(mouth, mouth_w, stroke * 2);
        lv_obj_set_pos(mouth, cx - mouth_w / 2, mouth_y);
      }
    } else {
      const int mw = mouth_w, mh = std::max(ui::px(10), mouth_w * 55 / 100);
      lv_obj_set_style_radius(mouth, LV_RADIUS_CIRCLE, 0);
      lv_obj_set_size(mouth, mw, mh);
      lv_obj_set_pos(mouth, cx - mw / 2, mouth_y - mh / 3);
      lv_obj_clear_flag(mouth_inner, LV_OBJ_FLAG_HIDDEN);
      lv_obj_set_style_radius(mouth_inner, LV_RADIUS_CIRCLE, 0);
      lv_obj_set_size(mouth_inner, mw - stroke * 2, mh);
      lv_obj_set_pos(mouth_inner, cx - (mw - stroke * 2) / 2, mouth_y - mh / 3 - stroke);
    }
  }
};
class BuddyDetailsCard : public tessera::Card {
 public:
  explicit BuddyDetailsCard(const tessera::Plugin *plugin) : plugin_(plugin) {}
  void open(const tessera::CardContext &c) override {
    title_ = ui::label(c.parent, Font::HEADLINE, theme::INK);
    lv_obj_set_width(title_, c.width);
    lv_obj_set_pos(title_, 0, ui::px(8));
    body_ = ui::text(c.parent, Font::BODY_LARGE, theme::MUTED);
    lv_obj_set_size(body_, c.width, c.height - ui::line_height(Font::HEADLINE) - ui::px(24));
    lv_obj_set_pos(body_, 0, ui::line_height(Font::HEADLINE) + ui::px(18));
  }
  void on_state(JsonObjectConst data) override {
    JsonObjectConst entities = data["entities"];
    const char *prob = entities["problem"]["state"] | "off";
    const bool has_prob = !strcmp(prob, "on") || !strcmp(prob, "problem") || !strcmp(prob, "true");
    const char *reason = entities["reason"]["state"] | "";
    ui::set_text(title_, plugin_->text(has_prob ? "problem" : "no_issues"));
    ui::set_tone(title_, has_prob ? Tone::ALERT : Tone::GOOD, theme::INK);
    ui::set_text(body_, (has_prob && reason[0]) ? reason : plugin_->text("no_issues"));
  }
  void on_theme() override { ui::set_color(body_, theme::MUTED); }
 private:
  const tessera::Plugin *plugin_;
  lv_obj_t *title_{}, *body_{};
};

class BuddyTile : public tessera::Tile {
 public:
  explicit BuddyTile(const tessera::Plugin *plugin) : plugin_(plugin) {}
  void create(const tessera::TileContext &c) override {
    tile_idx_ = c.tile;
    card_tint_ = c.options["card_tint"] | true;
    assist_ = roomy::text("idle");
    reason_ = roomy::text("");
    face_.build(c.parent, c.width, c.height, c.rows > 1 || c.full);
  }
  void on_state(JsonObjectConst data) override {
    JsonObjectConst entities = data["entities"];
    if (!entities.isNull()) {
      assist_ = roomy::text(entities["assist"]["state"] | "idle");
      const char *p = entities["problem"]["state"] | "off";
      problem_ = !strcmp(p, "on") || !strcmp(p, "problem") || !strcmp(p, "true");
      reason_ = roomy::text(entities["reason"]["state"] | "");
    }
    repaint(last_epoch_);
  }
  void on_tick(uint32_t epoch) override {
    last_epoch_ = epoch;
    if (pet_ticks_ > 0) pet_ticks_--;
    blink_ = (pet_ticks_ == 0) && (epoch % 4 == 0);
    repaint(epoch);
  }
  void on_tap() override {
    if (problem_) tessera::open_card(plugin_->plugin_id(), "details", "", tile_idx_);
    else { pet_ticks_ = 2; blink_ = false; repaint(last_epoch_); }
  }
  void on_theme() override { repaint(last_epoch_); }
 private:
  void repaint(uint32_t epoch) {
    const std::string assist_str = roomy::plain(assist_);
    const bool petted = pet_ticks_ > 0;
    ui::set_card_color(!card_tint_ ? CardColor::NONE : problem_ ? CardColor::RED : (assist_str == "listening") ? CardColor::GREEN : CardColor::NONE);
    face_.paint(assist_str, problem_, blink_, petted, epoch, ui::card_color());
    if (face_.status_lbl) {
      const char *key = problem_ ? "problem" : petted ? "petted" : (assist_str == "listening") ? "listening" : (assist_str == "thinking") ? "thinking" : (assist_str == "speaking") ? "speaking" : "idle";
      ui::set_text(face_.status_lbl, plugin_->text(key));
      ui::set_color(face_.status_lbl, problem_ ? theme::INK : theme::MUTED);
    }
  }
  const tessera::Plugin *plugin_;
  int tile_idx_ = -1, pet_ticks_ = 0;
  bool card_tint_ = true, problem_ = false, blink_ = false;
  uint32_t last_epoch_ = 0;
  tessera::Text assist_, reason_;
  FaceParts face_;
};

class BuddySaver : public tessera::Saver {
 public:
  explicit BuddySaver(const tessera::Plugin *plugin) : plugin_(plugin) {}
  void show(const tessera::SaverContext &c) override { assist_ = roomy::text("idle"); face_.build(c.parent, c.width, c.height, true); }
  void on_state(JsonObjectConst data) override {
    JsonObjectConst entities = data["entities"];
    if (!entities.isNull()) {
      assist_ = roomy::text(entities["assist"]["state"] | "idle");
      const char *p = entities["problem"]["state"] | "off";
      problem_ = !strcmp(p, "on") || !strcmp(p, "problem") || !strcmp(p, "true");
    }
    repaint(last_epoch_);
  }
  void on_tick(uint32_t epoch) override { last_epoch_ = epoch; blink_ = (epoch % 4 == 0); repaint(epoch); }
 private:
  void repaint(uint32_t epoch) {
    const std::string assist_str = roomy::plain(assist_);
    face_.paint(assist_str, problem_, blink_, false, epoch, ui::color(theme::CARD));
    if (face_.status_lbl) {
      const char *key = problem_ ? "problem" : (assist_str == "listening") ? "listening" : (assist_str == "thinking") ? "thinking" : (assist_str == "speaking") ? "speaking" : "idle";
      ui::set_text(face_.status_lbl, plugin_->text(key));
      ui::set_color(face_.status_lbl, theme::MUTED);
    }
  }
  const tessera::Plugin *plugin_;
  bool problem_ = false, blink_ = false;
  uint32_t last_epoch_ = 0;
  tessera::Text assist_;
  FaceParts face_;
};

void HaBuddy::setup() {
  add_tile("face", [this]() { return new BuddyTile(this); });
  add_card("details", [this]() { return new BuddyDetailsCard(this); }, false);
  add_saver("standby_face", tessera::SaverStep::OWN, [this]() { return new BuddySaver(this); });
}

}  // namespace esphome::ha_buddy
