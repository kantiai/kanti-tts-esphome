#pragma once

#include <atomic>
#include <string>

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include "esphome/components/speaker/speaker.h"
#include "esphome/core/automation.h"
#include "esphome/core/component.h"

namespace esphome {
namespace kanti_tts {

/// 24 kHz mono 16-bit speech in PSRAM.
struct Speech {
  int16_t *pcm{nullptr};
  size_t count{0};
  size_t capacity{0};
  ~Speech();
};

class KantiTTS : public Component {
 public:
  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::LATE; }

  void set_speaker(speaker::Speaker *speaker) { this->speaker_ = speaker; }
  Trigger<> *get_finished_trigger() { return &this->finished_trigger_; }

  /// Queue a text. Returns false when the text is blank or four texts already wait.
  bool speak(const std::string &text);
  /// True from the call to speak() until the last sound was played.
  bool is_speaking() const { return this->pending_ > 0; }

 protected:
  enum class State : uint8_t { IDLE, STARTING, PLAYING, STOPPING };
  static void work(void *arg);
  void start_();
  void done_();

  speaker::Speaker *speaker_{nullptr};
  Trigger<> finished_trigger_;
  QueueHandle_t texts_{nullptr};
  QueueHandle_t speeches_{nullptr};
  std::atomic<int> pending_{0};
  Speech *speech_{nullptr};
  size_t sent_{0};
  uint32_t since_{0};
  State state_{State::IDLE};
};

template<typename... Ts> class SpeakAction : public Action<Ts...> {
 public:
  explicit SpeakAction(KantiTTS *parent) : parent_(parent) {}
  TEMPLATABLE_VALUE(std::string, text)
  void play(const Ts &...x) override { this->parent_->speak(this->text_.value(x...)); }

 protected:
  KantiTTS *parent_;
};

}  // namespace kanti_tts
}  // namespace esphome
