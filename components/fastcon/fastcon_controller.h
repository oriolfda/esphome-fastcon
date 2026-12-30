#pragma once

#include "group_sync.h"
#include "response_trial.h"
#include "gatt_trial.h"
#include "circuit_presence.h"
#include "esphome/components/light/light_state.h"
#include <queue>
#include <mutex>
#include <vector>
#include "esphome/core/component.h"
#include "esphome/components/esp32_ble_server/ble_server.h"

namespace esphome
{
    namespace fastcon
    {

        class FastconLight;
        class FastconController : public Component
        {
        public:
            FastconController() = default;

            void setup() override;
            void loop() override;

            std::vector<uint8_t> get_light_data(light::LightState *state);
            std::vector<uint8_t> single_control(uint32_t addr, 
                                                const std::vector<uint8_t> &light_data,
                                                bool is_group);

            GroupSync<FastconLight> groups;
            CircuitMonitor power;
            ResponseTrial trial;
            GattTrial link_test;
            GattWatch watches[2];
            void arm_trial() {
                if (trial.active()) return;
                if (!power.mac.valid) trial.stop("Revisa MAC");
                else if (!is_queue_empty() || adv_state_ != AdvertiseState::IDLE) trial.stop("Cua ocupada");
                else trial.arm(millis());
            }
            bool queueCommand(uint32_t light_id_, const std::vector<uint8_t> &data, bool seed=false);

            void clear_queue();
            bool is_queue_empty() const
            {
                std::lock_guard<std::mutex> lock(queue_mutex_);
                return queue_.empty();
            }
            size_t get_queue_size() const
            {
                std::lock_guard<std::mutex> lock(queue_mutex_);
                return queue_.size();
            }
            void set_max_queue_size(size_t size) { max_queue_size_ = size; }

            void set_mesh_key(std::array<uint8_t, 4> key) { mesh_key_ = key; }
            void set_adv_interval_min(uint16_t val) { adv_interval_min_ = val; }
            void set_adv_interval_max(uint16_t val)
            {
                adv_interval_max_ = val;
                if (adv_interval_max_ < adv_interval_min_)
                {
                    adv_interval_max_ = adv_interval_min_;
                }
            }
            void set_adv_duration(uint16_t val) { adv_duration_ = val; }
            void set_adv_gap(uint16_t val) { adv_gap_ = val; }

            // Getters per a les variables (opcional)
            bool get_last_has_rgb() const { return last_has_rgb_; }
            bool get_last_has_warm() const { return last_has_warm_; }

        protected:
            struct Command
            {
                std::vector<uint8_t> data;
                uint32_t timestamp;
                bool seed{false};
                uint8_t retries{0};
                static constexpr uint8_t MAX_RETRIES = 3;
            };

            std::queue<Command> queue_;
            mutable std::mutex queue_mutex_;
            size_t max_queue_size_{100};

            enum class AdvertiseState
            {
                IDLE,
                ADVERTISING,
                GAP
            };

            AdvertiseState adv_state_{AdvertiseState::IDLE};
            uint32_t state_start_time_{0};

            // Protocol implementation
            std::vector<uint8_t> generate_command(uint8_t n, uint32_t light_id_, const std::vector<uint8_t> &data, bool forward = true);

            std::array<uint8_t, 4> mesh_key_{};

            uint16_t adv_interval_min_{0x20};
            uint16_t adv_interval_max_{0x40};
            uint16_t adv_duration_{50};
            uint16_t adv_gap_{10};

            // VARIABLES DE CLASSE AFEGIDES
            bool last_has_rgb_ = false;
            bool last_has_warm_ = false;  // O has_temp, depenent del que vulguis

            static const uint16_t MANUFACTURER_DATA_ID = 0xfff0;
        };

    } // namespace fastcon
} // namespace esphome