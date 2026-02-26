#include <gpiod.hpp>
#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <csignal>
#include <atomic>
#include <fstream>
#include <string>
#include <mutex>

std::atomic<bool> running(true);
std::mutex data_mutex;

std::vector<int> global_buffer(4, 10);
bool is_market_open = false; 

enum MarketTrend { UP, DOWN, CLOSED_TREND };
MarketTrend global_trend = CLOSED_TREND;

//버저 제어를 위한 전역 변수와 함수
void play_buzzer_async(::gpiod::line_request& request) {
    // 메인 루프를 방해하지 않기 위해 별도 스레드에서 실행
    for (int note = 0; note < 3; ++note) {
        int delay_us = 500 - (note * 100);
        for (int i = 0; i < 100; ++i) {
            request.set_value(12, ::gpiod::line::value::ACTIVE);
            std::this_thread::sleep_for(std::chrono::microseconds(delay_us));
            request.set_value(12, ::gpiod::line::value::INACTIVE);
            std::this_thread::sleep_for(std::chrono::microseconds(delay_us));
        }
    }
}

void signal_handler(int signum) { running = false; }

const std::vector<::gpiod::line::offset> SEG_PINS = {16, 21, 19, 6, 5, 20, 26, 13}; 
const std::vector<::gpiod::line::offset> DIG_PINS = {14, 15, 18, 23}; 
const ::gpiod::line::offset RED_LED = 27;
const ::gpiod::line::offset BLUE_LED = 17;
const ::gpiod::line::offset BUZZER_PIN = 12; 

const int FONT[11][7] = {
    {1, 1, 1, 1, 1, 1, 0}, {0, 1, 1, 0, 0, 0, 0}, {1, 1, 0, 1, 1, 0, 1}, 
    {1, 1, 1, 1, 0, 0, 1}, {0, 1, 1, 0, 0, 1, 1}, {1, 0, 1, 1, 0, 1, 1}, 
    {1, 0, 1, 1, 1, 1, 1}, {1, 1, 1, 0, 0, 1, 0}, {1, 1, 1, 1, 1, 1, 1}, 
    {1, 1, 1, 1, 0, 1, 1}, {0, 0, 0, 0, 0, 0, 0}
};

void file_reader_thread() {
    while (running) {
        std::ifstream file("sp500.txt");
        std::string raw_str = "";
        if (file.is_open()) file >> raw_str;

        if (!raw_str.empty()) {
            std::lock_guard<std::mutex> lock(data_mutex);
            if (raw_str == "OFF") {
                is_market_open = false;
                global_trend = CLOSED_TREND;
            } else {
                is_market_open = true;
                int start_idx = (raw_str[0] == '+' || raw_str[0] == '-') ? 1 : 0;
                global_trend = (raw_str[0] == '-') ? DOWN : UP;

                std::vector<int> temp_buf;
                for (size_t i = start_idx; i < raw_str.length(); ++i) {
                    if (raw_str[i] == '.') break;
                    if (isdigit(raw_str[i])) temp_buf.push_back(raw_str[i] - '0');
                    if (temp_buf.size() >= 4) break;
                }
                while (temp_buf.size() < 4) temp_buf.insert(temp_buf.begin(), 10);
                global_buffer = temp_buf;
            }
        }
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}

int main() {
    std::signal(SIGINT, signal_handler);
    bool last_state = false;

    try {
        ::gpiod::chip chip("/dev/gpiochip4");
        auto settings = ::gpiod::line_settings().set_direction(::gpiod::line::direction::OUTPUT);
        
        auto request = chip.prepare_request()
            .set_consumer("nasdaq_full_system")
            .add_line_settings(SEG_PINS, settings)
            .add_line_settings(DIG_PINS, settings)
            .add_line_settings({RED_LED, BLUE_LED, BUZZER_PIN}, settings)
            .do_request();

        std::thread updater(file_reader_thread);
        std::cout << "시스템 가동 중..." << std::endl;

        while (running) {
            bool current_state_open;
            MarketTrend current_trend;
            int current_view[4];

            {
                std::lock_guard<std::mutex> lock(data_mutex);
                current_state_open = is_market_open;
                current_trend = global_trend;
                for (int i = 0; i < 4; ++i) current_view[i] = global_buffer[i];
            }

            // 1. 개장 알람 처리
            if (!last_state && current_state_open) {
                std::thread buzzer_thread(play_buzzer_async, std::ref(request));
                buzzer_thread.detach(); 
            }
            last_state = current_state_open;

            if (!current_state_open) {
                // 휴장 시 모든 출력 끄기
                for (auto d : DIG_PINS) request.set_value(d, ::gpiod::line::value::INACTIVE);
                request.set_value(RED_LED, ::gpiod::line::value::INACTIVE);
                request.set_value(BLUE_LED, ::gpiod::line::value::INACTIVE);
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                continue;
            }

            // 2. 트렌드 LED 업데이트
            request.set_value(RED_LED, (current_trend == UP) ? ::gpiod::line::value::ACTIVE : ::gpiod::line::value::INACTIVE);
            request.set_value(BLUE_LED, (current_trend == DOWN) ? ::gpiod::line::value::ACTIVE : ::gpiod::line::value::INACTIVE);

            // 3. 7세그먼트 멀티플렉싱
            for (int i = 0; i < 4; ++i) {
                for (auto dig : DIG_PINS) request.set_value(dig, ::gpiod::line::value::INACTIVE);

                int val = current_view[i];
                for (size_t j = 0; j < 7; ++j) {
                    request.set_value(SEG_PINS[j], FONT[val][j] ? ::gpiod::line::value::ACTIVE : ::gpiod::line::value::INACTIVE);
                }
                request.set_value(DIG_PINS[i], ::gpiod::line::value::ACTIVE);
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
        }
        updater.join();
    } catch (const std::exception& e) {
        std::cerr << "에러: " << e.what() << std::endl;
    }
    return 0;
}