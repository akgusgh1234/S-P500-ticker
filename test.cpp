#include <gpiod.hpp>
#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <csignal>
#include <atomic>

// 전역 실행 플래그 (안전 종료용)
std::atomic<bool> running(true);

void signal_handler(int signum) {
    std::cout << "\n[종료 신호 감지] 1234 출력을 멈추고 하드웨어를 안전하게 초기화합니다." << std::endl;
    running = false;
}

// 현호님이 연결한 핀 번호 (BCM)
const std::vector<::gpiod::line::offset> SEG_PINS = {16, 21, 19, 6, 5, 20, 26, 13}; // A~DP
const std::vector<::gpiod::line::offset> DIG_PINS = {14, 15, 18, 23};           // D1~D4 (Tr 1~4)

// 0~9 폰트 데이터
const int FONT[10][7] = {
    {1, 1, 1, 1, 1, 1, 0}, {0, 1, 1, 0, 0, 0, 0}, {1, 1, 0, 1, 1, 0, 1},
    {1, 1, 1, 1, 0, 0, 1}, {0, 1, 1, 0, 0, 1, 1}, {1, 0, 1, 1, 0, 1, 1},
    {1, 0, 1, 1, 1, 1, 1}, {1, 1, 1, 0, 0, 1, 0}, {1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 0, 1, 1}
};

int main() {
    std::signal(SIGINT, signal_handler);

    try {
        ::gpiod::chip chip("/dev/gpiochip4");
        auto settings = ::gpiod::line_settings().set_direction(::gpiod::line::direction::OUTPUT);
        
        auto request = chip.prepare_request()
            .set_consumer("multiplex_1234")
            .add_line_settings(SEG_PINS, settings)
            .add_line_settings(DIG_PINS, settings)
            .do_request();

        // 각 자리에 띄울 숫자 배열 (1, 2, 3, 4)
        int target_sequence[4] = {1,5,5,7}; 

        std::cout << "멀티플렉싱 "<<target_sequence<<"  출력 시작! (종료: Ctrl+C)" << std::endl;

        while (running) {
            for (int i = 0; i < 4; ++i) {
                if (!running) break;

                // 1. 잔상(Ghosting) 방지: 먼저 모든 자릿수의 트랜지스터를 끕니다.
                for (auto dig : DIG_PINS) {
                    request.set_value(dig, ::gpiod::line::value::INACTIVE);
                }

                // 2. 현재 자릿수(i)에 들어갈 숫자의 획을 세팅합니다.
                int current_num = target_sequence[i];
                for (size_t j = 0; j < 7; ++j) {
                    auto val = FONT[current_num][j] ? ::gpiod::line::value::ACTIVE : ::gpiod::line::value::INACTIVE;
                    request.set_value(SEG_PINS[j], val);
                }
                request.set_value(SEG_PINS[7], ::gpiod::line::value::INACTIVE); // DP 끄기

                // 3. 세팅이 완료되면 현재 자릿수(i)의 트랜지스터만 딱 켭니다.
                request.set_value(DIG_PINS[i], ::gpiod::line::value::ACTIVE);

                // 4. 인간의 눈이 잔상을 기억하도록 아주 짧은 시간(2ms) 유지합니다.
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
        }

        // 프로그램 종료 시 전체 소등
        for (auto dig : DIG_PINS) request.set_value(dig, ::gpiod::line::value::INACTIVE);
        for (auto seg : SEG_PINS) request.set_value(seg, ::gpiod::line::value::INACTIVE);

    } catch (const std::exception& e) {
        std::cerr << "에러 발생: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}