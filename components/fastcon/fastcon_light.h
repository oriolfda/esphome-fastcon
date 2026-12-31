#pragma once

#include <array>
#include <vector>
#include "esphome/core/component.h"
#include "esphome/components/light/light_output.h"
#include "fastcon_controller.h"

namespace esphome
{
    namespace fastcon
    {
        enum class LightState
        {
            OFF,
            WARM_WHITE,
            RGB
        };

        class FastconLight : public Component, public light::LightOutput
        {
        public:
            void set_light_id(uint32_t light_id = 0) { light_id_ = light_id; is_group_ = false; }
            void set_group_id(uint32_t group_id = 0) { light_id_ = group_id; is_group_ = true; } // <-- New - group ID            

            FastconLight(uint8_t light_id) : light_id_(light_id) {}
    
            const char *display_key = "";
            void set_display_key(const char *key) { display_key = key; }
            void setup() override;
            void bind_state(light::LightState *s) { state_ = s; }
            void dawn_off() {
                if (state_) state_->turn_off().set_transition_length(0u).perform();
            }
            void retry_dawn_off() {
                // Retry a missed radio transmission only while HA still requests OFF.
                if (state_ && !state_->remote_values.is_on() && !state_->current_values.is_on())
                    this->write_state(state_);
            }
            bool set_indicator(bool on);
            light::LightTraits get_traits() override;
            void write_state(light::LightState *state) override;
            void set_controller(FastconController *controller);
            void set_supports_cwww(bool v) { supports_cwww_ = v; }
            void set_has_rgb(bool v) { has_rgb_ = v; }
            void set_has_warm(bool v) { has_warm_ = v; }

        protected:
            light::LightState *state_{nullptr};
            FastconController *controller_{nullptr};
            uint8_t light_id_;
            bool is_group_{false};  // <-- NEW - Indicate this is a group
            bool has_rgb_{false};
            bool has_warm_{false};
            bool supports_cwww_{false};
        };
    } // namespace fastcon
} // namespace esphome
