#include <algorithm>
#include <cstdio>
#include "esphome/core/log.h"
#include "fastcon_light.h"
#include "fastcon_cct.h"
#include "fastcon_controller.h"
#include "utils.h"

namespace esphome
{
    namespace fastcon
    {
        static const char *const TAG = "fastcon.light";

        void FastconLight::setup()
        {
            if (this->controller_ == nullptr)
            {
                ESP_LOGE(TAG, "Controller not set for light %d!", this->light_id_);
                this->mark_failed();
                return;
            }
            ESP_LOGCONFIG(TAG, "Setting up Fastcon BLE light (ID: %d)...", this->light_id_);
            
            ESP_LOGCONFIG(TAG, "  Fastcon Light: %s ID: %u", 
                is_group_ ? "Grup" : "Individual", light_id_);
        }

        void FastconLight::set_controller(FastconController *controller)
        {
            this->controller_ = controller;
        }

        light::LightTraits FastconLight::get_traits()
        {
            auto traits = light::LightTraits();
            traits.set_supported_color_modes({light::ColorMode::RGB, light::ColorMode::WHITE, light::ColorMode::COLD_WARM_WHITE});
            traits.set_min_mireds(cct::COLD_MIREDS);
            traits.set_max_mireds(cct::WARM_MIREDS);
            return traits;
        }

        bool FastconLight::set_indicator(bool on)
        {
            if (state_->remote_values.is_on() == on && state_->current_values.is_on() == on)
                return true;
            auto projected = state_->remote_values;
            projected.set_state(on);
            if (!state_->set_external_state(projected)) return false;
            ESP_LOGD("fastcon.sync", "Mirror %s %u -> %s (no BLE)",
                     is_group_ ? "group" : "light", light_id_, on ? "ON" : "OFF");
            return true;
        }

        void FastconLight::write_state(light::LightState *state)
        {
            // Get the light data bits from the state
            auto light_data = this->controller_->get_light_data(state);

            // Debug output - print the light state values
            bool is_on = state->current_values.is_on();
            float brightness = ((light_data[0] & 0x7F) / 127.0f) * 100.0f;
            if (light_data.size() == 1)
            {
                ESP_LOGD(TAG, "Writing state: light_id=%d, on=%d, brightness=%.1f%%", light_id_, is_on, brightness);
            }
            else
            {
                auto r = light_data[2];
                auto g = light_data[3];
                auto b = light_data[1];
                auto warm = light_data[4];
                auto cold = light_data[5];
                ESP_LOGD(TAG, "Writing state: light_id=%d, on=%d, brightness=%.1f%%, rgb=(%d,%d,%d), warm=%d, cold=%d", light_id_, is_on, brightness, r, g, b, warm, cold);
            }

            // Generate the advertisement payload
            auto adv_data = this->controller_->single_control(this->light_id_, light_data, this->is_group_);

            // Debug output - print payload as hex
            auto hex_str = vector_to_hex_string(adv_data);
            ESP_LOGD(TAG, "Advertisement Payload (%zu bytes): %s", adv_data.size(), hex_str.data());

            // Send the advertisement
            const bool seed = this->controller_->trial.capture(light_id_, is_group_, light_data, millis());
            const bool accepted = this->controller_->queueCommand(this->light_id_, adv_data, seed);
            if(seed && !accepted) this->controller_->trial.stop("Cua plena");
            ESP_LOGD("fastcon.sync", "TX %s %u -> %s mode=%u queued=%d",
                     is_group_ ? "group" : "light", light_id_, is_on ? "ON" : "OFF",
                     static_cast<unsigned>(state->current_values.get_color_mode()), accepted);
            if (accepted) {
                unsigned r = 255, g = 255, b = 255;
                if (light_data.size() >= 6) {
                    if (light_data[4] || light_data[5]) {
                        const unsigned k = 255u * light_data[5] / (light_data[4] + light_data[5]);
                        r = 255 - 36*k/255; g = 170 + 67*k/255; b = 94 + 161*k/255;
                    } else if (light_data[1] || light_data[2] || light_data[3]) {
                        r = light_data[2]; g = light_data[3]; b = light_data[1];
                    }
                }
                unsigned level = std::max(1u, (light_data[0] & 127u) * 255 / 127);
                this->controller_->groups.record_color(this, is_on ? (r<<24 | g<<16 | b<<8 | level) : 0u);
            }
            this->controller_->groups.apply(this, is_on, accepted);
#ifdef ESPHOME_LOG_HAS_DEBUG
            char summary[160]{};
            size_t used = 0;
            this->controller_->groups.visit_on([&](FastconLight *out) {
                if (used + 6 >= sizeof(summary)) return;
                int n = std::snprintf(summary + used, sizeof(summary) - used, " %c%u",
                                      out->is_group_ ? 'G' : 'L', unsigned(out->light_id_));
                if (n > 0) used += size_t(n);
            });
            ESP_LOGD("fastcon.sync", "Snapshot linked ON:%s", used ? summary : " none");
#endif
        }
    } // namespace fastcon
} // namespace esphome
