#include "kanti_tts.h"

#include <cstring>

#include <esp_heap_caps.h>
#include <freertos/task.h>
#include <kanti.h>

#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome {
namespace kanti_tts {

static const char *const TAG = "kanti_tts";
static const uint32_t SPEAKER_TIMEOUT_MS = 5000;

Speech::~Speech() { heap_caps_free(this->pcm); }

static int append(const int16_t *pcm, size_t count, void *user) {
  auto *speech = static_cast<Speech *>(user);
  if (speech->count + count > speech->capacity) {
    size_t capacity = speech->capacity ? speech->capacity * 2 : 48000;
    auto *grown = static_cast<int16_t *>(
        heap_caps_realloc(speech->pcm, capacity * sizeof(int16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (grown == nullptr)
      return 1;
    speech->pcm = grown;
    speech->capacity = capacity;
  }
  memcpy(speech->pcm + speech->count, pcm, count * sizeof(int16_t));
  speech->count += count;
  return 0;
}

void KantiTTS::setup() {
  this->texts_ = xQueueCreate(4, sizeof(char *));
  this->speeches_ = xQueueCreate(1, sizeof(Speech *));
  if (this->texts_ == nullptr || this->speeches_ == nullptr ||
      xTaskCreate(work, "kanti_tts", 12288, this, 1, nullptr) != pdPASS) {
    ESP_LOGE(TAG, "Not enough memory for the voice task");
    this->mark_failed();
  }
}

void KantiTTS::dump_config() {
  ESP_LOGCONFIG(TAG, "Kanti TTS 1.0.2:\n  Sound: %d Hz, 16 bit, mono", KANTI_SAMPLE_RATE);
}

bool KantiTTS::speak(const std::string &text) {
  if (this->is_failed() || this->texts_ == nullptr)
    return false;
  if (text.find_first_not_of(" \t\r\n") == std::string::npos) {
    ESP_LOGW(TAG, "Nothing to say: the text is blank");
    return false;
  }
  char *copy = strdup(text.c_str());
  if (copy == nullptr)
    return false;
  this->pending_++;
  if (xQueueSend(this->texts_, &copy, 0) == pdTRUE)
    return true;
  this->pending_--;
  free(copy);
  ESP_LOGW(TAG, "Four texts already wait, this one was dropped");
  return false;
}

/// Makes speech away from the main loop. The loop alone talks to the speaker.
void KantiTTS::work(void *arg) {
  auto *self = static_cast<KantiTTS *>(arg);
  while (true) {
    char *text;
    if (xQueueReceive(self->texts_, &text, portMAX_DELAY) != pdTRUE)
      continue;
    auto *speech = new Speech();
    kanti_result result = kanti_stream(text, KANTI_SEED, append, speech);
    free(text);
    if (result.status != KANTI_OK) {
      ESP_LOGE(TAG, "%s", result.status == KANTI_SINK_ERROR ? "Not enough PSRAM for this text" : "No speech for this text");
      speech->count = 0;
    }
    xQueueSend(self->speeches_, &speech, portMAX_DELAY);
  }
}

void KantiTTS::done_() {
  delete this->speech_;
  this->speech_ = nullptr;
  this->state_ = State::IDLE;
  this->pending_--;
  this->finished_trigger_.trigger();
}

void KantiTTS::start_() {
  this->speaker_->set_audio_stream_info(audio::AudioStreamInfo(16, 1, KANTI_SAMPLE_RATE));
  this->speaker_->start();
  this->since_ = millis();
  this->state_ = State::PLAYING;
}

void KantiTTS::loop() {
  switch (this->state_) {
    case State::IDLE:
      if (this->speeches_ == nullptr || xQueueReceive(this->speeches_, &this->speech_, 0) != pdTRUE)
        return;
      if (this->speech_->count == 0) {
        this->done_();
        return;
      }
      this->sent_ = 0;
      this->since_ = millis();
      if (!this->speaker_->is_stopped())
        this->speaker_->finish();
      this->state_ = State::STARTING;
      return;

    case State::STARTING:
      // Another sound may still be playing. Let it end first.
      if (this->speaker_->is_stopped()) {
        this->start_();
      } else if (millis() - this->since_ > SPEAKER_TIMEOUT_MS) {
        ESP_LOGW(TAG, "The speaker is busy");
        this->done_();
      }
      return;

    case State::PLAYING: {
      const size_t total = this->speech_->count * sizeof(int16_t);
      const size_t wrote =
          this->speaker_->play(reinterpret_cast<const uint8_t *>(this->speech_->pcm) + this->sent_, total - this->sent_);
      this->sent_ += wrote;
      if (wrote != 0)
        this->since_ = millis();
      if (this->sent_ >= total) {
        this->speaker_->finish();
        this->since_ = millis();
        this->state_ = State::STOPPING;
      } else if (millis() - this->since_ > SPEAKER_TIMEOUT_MS) {
        ESP_LOGE(TAG, "The speaker takes no sound. Check its sample rate and pins");
        this->speaker_->stop();
        this->done_();
      }
      return;
    }

    case State::STOPPING:
      if (this->speaker_->is_stopped() || millis() - this->since_ > SPEAKER_TIMEOUT_MS)
        this->done_();
      return;
  }
}

}  // namespace kanti_tts
}  // namespace esphome
