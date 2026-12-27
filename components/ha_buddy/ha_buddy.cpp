#include "ha_buddy.h"
#include <algorithm>
#include <cstring>
#include <string>
#include <string_view>
#include <ctime>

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

  void paint(std::string_view assist, bool problem, bool blinking, bool petted,
             uint32_t epoch, lv_color_t bg_cutout) {
    Tone tone = problem ? Tone::ALERT : (assist == "listening") ? Tone::GOOD : (assist == "thinking") ? Tone::BUSY : Tone::ACCENT;
    for (lv_obj_t *obj : {eye_l, eye_r, lid_l, lid_r, brow_l, brow_r, mouth}) ui::set_fill(obj, tone, theme::ACCENT);
    lv_obj_set_style_bg_color(mouth_inner, bg_cutout, 0);

    const int r = (assist == "listening" && !problem) ? eye_r_big : eye_r_norm;
    const int lid_w = eye_r_norm * 2 + ui::px(4);
    const int lid_h = std::max(2, ui::px(3));
    const bool closed = blinking || (petted && !problem);

    for (lv_obj_t *obj : {eye_l, eye_r, pupil_l, pupil_r}) lv_obj_set_hidden(obj, closed);
    lv_obj_set_hidden(lid_l, !closed);
    lv_obj_set_hidden(lid_r, !closed);

    if (closed) {
      lv_obj_set_size(lid_l, lid_w, lid_h);
      lv_obj_set_size(lid_r, lid_w, lid_h);
      lv_obj_set_pos(lid_l, cx - eye_dx - lid_w / 2, eye_y - lid_h / 2);
      lv_obj_set_pos(lid_r, cx + eye_dx - lid_w / 2, eye_y - lid_h / 2);
    } else {
      lv_obj_set_size(eye_l, r * 2, r * 2);
      lv_obj_set_size(eye_r, r * 2, r * 2);
      lv_obj_set_pos(eye_l, cx - eye_dx - r, eye_y - r);
      lv_obj_set_pos(eye_r, cx + eye_dx - r, eye_y - r);

      const int pr = std::max(2, r * 30 / 100);
      lv_obj_set_size(pupil_l, pr * 2, pr * 2);
      lv_obj_set_size(pupil_r, pr * 2, pr * 2);
      lv_obj_set_pos(pupil_l, cx - eye_dx - r / 2, eye_y - r / 2);
      lv_obj_set_pos(pupil_r, cx + eye_dx - r / 2, eye_y - r / 2);
    }
    const int brow_w = eye_r_norm * 2, brow_h = std::max(2, ui::px(3)), brow_y = eye_y - eye_r_big - ui::px(6);
    const bool show_brows = problem || assist == "thinking";
    lv_obj_set_hidden(brow_l, !show_brows);
    lv_obj_set_hidden(brow_r, !show_brows);
    if (show_brows) {
      lv_obj_set_size(brow_l, brow_w, brow_h);
      lv_obj_set_size(brow_r, brow_w, brow_h);
      lv_obj_set_pos(brow_l, cx - eye_dx - brow_w / 2, brow_y + (problem ? 0 : ui::px(2)));
      lv_obj_set_pos(brow_r, cx + eye_dx - brow_w / 2, brow_y + (problem ? 0 : -ui::px(3)));
      ui::rotate(brow_l, problem ? -18 : 0);
      ui::rotate(brow_r, problem ? 18 : -12);
    }

    const int stroke = std::max(2, ui::px(3));
    if (problem) {
      const int mw = mouth_w, mh = std::max(ui::px(8), mouth_w / 2);
      lv_obj_set_style_radius(mouth, LV_RADIUS_CIRCLE, 0);
      lv_obj_set_size(mouth, mw, mh);
      lv_obj_set_pos(mouth, cx - mw / 2, mouth_y);
      lv_obj_set_hidden(mouth_inner, false);
      lv_obj_set_style_radius(mouth_inner, LV_RADIUS_CIRCLE, 0);
      lv_obj_set_size(mouth_inner, mw - stroke * 2, mh);
      lv_obj_set_pos(mouth_inner, cx - (mw - stroke * 2) / 2, mouth_y + stroke);
    } else if (assist == "listening") {
      const int mr = std::max(ui::px(6), mouth_w * 35 / 100);
      lv_obj_set_style_radius(mouth, LV_RADIUS_CIRCLE, 0);
      lv_obj_set_size(mouth, mr * 2, mr * 2);
      lv_obj_set_pos(mouth, cx - mr, mouth_y - mr / 2);
      lv_obj_set_hidden(mouth_inner, false);
      lv_obj_set_style_radius(mouth_inner, LV_RADIUS_CIRCLE, 0);
      lv_obj_set_size(mouth_inner, (mr - stroke) * 2, (mr - stroke) * 2);
      lv_obj_set_pos(mouth_inner, cx - (mr - stroke), mouth_y - mr / 2 + stroke);
    } else if (assist == "thinking") {
      lv_obj_set_hidden(mouth_inner, true);
      lv_obj_set_style_radius(mouth, stroke, 0);
      lv_obj_set_size(mouth, mouth_w * 75 / 100, stroke + 1);
      lv_obj_set_pos(mouth, cx - (mouth_w * 75 / 100) / 2, mouth_y);
    } else if (assist == "speaking") {
      lv_obj_set_hidden(mouth_inner, true);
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
      lv_obj_set_hidden(mouth_inner, false);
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
    assist_ = roomy::text(std::string_view("idle"));
    reason_ = roomy::text(std::string_view(""));
    face_.build(c.parent, c.width, c.height, c.rows > 1 || c.full);
  }
  void on_state(JsonObjectConst data) override {
    JsonObjectConst entities = data["entities"];
    if (!entities.isNull()) {
      assist_ = roomy::text(std::string_view(entities["assist"]["state"] | "idle"));
      const char *p = entities["problem"]["state"] | "off";
      problem_ = !strcmp(p, "on") || !strcmp(p, "problem") || !strcmp(p, "true");
      reason_ = roomy::text(std::string_view(entities["reason"]["state"] | ""));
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
    const std::string_view assist_sv = roomy::plain(assist_);
    const bool petted = pet_ticks_ > 0;
    ui::set_card_color(!card_tint_ ? CardColor::NONE : problem_ ? CardColor::RED : (assist_sv == "listening") ? CardColor::GREEN : CardColor::NONE);
    face_.paint(assist_sv, problem_, blink_, petted, epoch, ui::card_color());
    if (face_.status_lbl) {
      const char *key = problem_ ? "problem" : petted ? "petted" : (assist_sv == "listening") ? "listening" : (assist_sv == "thinking") ? "thinking" : (assist_sv == "speaking") ? "speaking" : "idle";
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

  void show(const tessera::SaverContext &c) override {
    use_24h_ = c.use_24h;
    assist_ = roomy::text(std::string_view("idle"));
    temp_str_ = roomy::text(std::string_view(""));

    const int pad = ui::px(10);
    const int time_h = ui::line_height(Font::DISPLAY);
    const int date_h = ui::line_height(Font::BODY);
    const int header_h = time_h + date_h + ui::px(8);

    // Digital Clock at the top
    time_lbl_ = ui::label(c.parent, Font::DISPLAY, theme::INK);
    lv_obj_set_width(time_lbl_, c.width);
    lv_obj_set_style_text_align(time_lbl_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(time_lbl_, 0, pad);

    // Date directly below the clock
    date_lbl_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    lv_obj_set_width(date_lbl_, c.width);
    lv_obj_set_style_text_align(date_lbl_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(date_lbl_, 0, pad + time_h + ui::px(2));

    // Container for Face + Bottom Status/Temp below the clock
    face_box_ = lv_obj_create(c.parent);
    lv_obj_remove_style_all(face_box_);
    const int box_y = pad + header_h;
    const int box_h = std::max(ui::px(60), c.height - box_y - pad);
    lv_obj_set_size(face_box_, c.width, box_h);
    lv_obj_set_pos(face_box_, 0, box_y);

    face_.build(face_box_, c.width, box_h, true);
  }

  void on_state(JsonObjectConst data) override {
    JsonObjectConst entities = data["entities"];
    if (!entities.isNull()) {
      assist_ = roomy::text(std::string_view(entities["assist"]["state"] | "idle"));
      const char *p = entities["problem"]["state"] | "off";
      problem_ = !strcmp(p, "on") || !strcmp(p, "problem") || !strcmp(p, "true");

      const char *t_val = entities["temp"]["state"] | "";
      const char *t_unit = entities["temp"]["attributes"]["unit_of_measurement"] | "";
      if (t_val[0] && strcmp(t_val, "unknown") != 0 && strcmp(t_val, "unavailable") != 0) {
        std::string combined = std::string(t_val) + (t_unit[0] ? std::string(" ") + t_unit : " °C");
        temp_str_ = roomy::text(combined);
      } else {
        temp_str_ = roomy::text(std::string_view(""));
      }
    }
    repaint(last_epoch_);
  }

  void on_tick(uint32_t epoch) override {
    last_epoch_ = epoch;
    blink_ = (epoch % 4 == 0);
    repaint(epoch);
  }

  void on_theme() override {
    ui::set_color(time_lbl_, theme::INK);
    ui::set_color(date_lbl_, theme::MUTED);
    repaint(last_epoch_);
  }

 private:
  void update_clock() {
    time_t now = time(nullptr);
    struct tm timeinfo {};
    localtime_r(&now, &timeinfo);

    char time_buf[16];
    if (timeinfo.tm_year > 100) {
      strftime(time_buf, sizeof(time_buf), use_24h_ ? "%H:%M" : "%I:%M %p", &timeinfo);
      char date_buf[40];
      strftime(date_buf, sizeof(date_buf), "%a, %d.%m.%Y", &timeinfo);
      ui::set_text(time_lbl_, time_buf);
      ui::set_text(date_lbl_, date_buf);
    } else {
      ui::set_text(time_lbl_, "--:--");
      ui::set_text(date_lbl_, "");
    }
  }

  void repaint(uint32_t epoch) {
    update_clock();
    const std::string_view assist_sv = roomy::plain(assist_);
    face_.paint(assist_sv, problem_, blink_, false, epoch, ui::color(theme::CARD));

    if (face_.status_lbl) {
      const char *key = problem_ ? "problem"
                        : (assist_sv == "listening") ? "listening"
                        : (assist_sv == "thinking")  ? "thinking"
                        : (assist_sv == "speaking")  ? "speaking"
                                                      : "idle";
      const std::string_view temp_sv = roomy::plain(temp_str_);
      if (!temp_sv.empty()) {
        std::string footer = std::string(temp_sv) + "  •  " + plugin_->text(key);
        ui::set_text(face_.status_lbl, footer);
      } else {
        ui::set_text(face_.status_lbl, plugin_->text(key));
      }
      ui::set_color(face_.status_lbl, problem_ ? theme::ALERT : theme::MUTED);
    }
  }

  const tessera::Plugin *plugin_;
  bool use_24h_ = true;
  bool problem_ = false;
  bool blink_ = false;
  uint32_t last_epoch_ = 0;
  lv_obj_t *time_lbl_{};
  lv_obj_t *date_lbl_{};
  lv_obj_t *face_box_{};
  tessera::Text assist_;
  tessera::Text temp_str_;
  FaceParts face_;
};

void HaBuddy::setup() {
  add_tile("face", [this]() { return new BuddyTile(this); });
  add_card("details", [this]() { return new BuddyDetailsCard(this); }, false);
  add_saver("standby_face", tessera::SaverStep::ENTITY, [this]() { return new BuddySaver(this); });
}

}  // namespace esphome::ha_buddy

