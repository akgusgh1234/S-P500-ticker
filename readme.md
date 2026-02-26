# 📈 NASDAQ/S&P 500 Real-time Ticker & Alarm System

라즈베리 파이 5와 C++/Python을 활용하여 미국 나스닥(S&P 500) 지수를 실시간으로 모니터링하고, 7세그먼트 디스플레이와 LED, 부저를 통해 시장 상태를 시각 및 청각적으로 알리는 임베디드 시스템입니다.

## 🛠 주요 기능
- **실시간 데이터 크롤링**: yfinance를 사용하여 S&P 500 지수를 10초 간격으로 수집합니다.
- **스마트 디스플레이**: 4자리 7세그먼트(FND)를 통해 지수를 표시하며, 장외 시간에는 "OFF" 상태를 유지합니다.
- **시장 트렌드 인디케이터**: 전일 종가 대비 상승(Red LED) 및 하락(Blue LED) 상태를 실시간으로 표시합니다.
- **개장 알람(Opening Bell)**: 장외 상태에서 장중 상태로 전환되는 시점에 피에조 부저를 통해 오프닝 벨 멜로디를 출력합니다.
- **백그라운드 자동화**: systemd 서비스를 등록하여 라즈베리 파이 부팅 시 프로그램이 자동으로 실행되고 유지됩니다.

## 🔌 하드웨어 구성 (Wiring)
라즈베리 파이 5의 GPIO 핀맵을 기준으로 아래와 같이 연결합니다.

| 컴포넌트 | 기능 | GPIO 핀 (BCM) |
| --- | --- | --- |
| 7-Segment (Segment) | A, B, C, D, E, F, G, DP | 16, 21, 19, 6, 5, 20, 26, 13 |
| 7-Segment (Digit) | D1, D2, D3, D4 | 14, 15, 18, 23 |
| Indicator LED | 상승(RED), 하락(BLUE) | 27, 17 |
| Piezo Buzzer | 알람 출력 | 12 |

## 💻 소프트웨어 환경 및 설치

### 1. 요구 사항
- **OS**: Raspberry Pi OS (Bookworm 이상 권장)
- **Language**: C++ (g++), Python 3.x
- **Library**: libgpiod, yfinance, pytz

### 2. 의존성 설치
```bash
# 시스템 라이브러리 설치
sudo apt update
sudo apt install libgpiod-dev g++ python3-venv

# 파이썬 가상 환경 설정 및 라이브러리 설치
python3 -m venv nasdaq_env
source nasdaq_env/bin/activate
pip install yfinance pytz
```

### 3. 컴파일 (C++)
```bash
g++ -o nasdaq_app nasdaq.cpp -lgpiodcpp -lpthread
```

## 🚀 실행 방법

### 수동 실행
```bash
# 1. 데이터 크롤러 실행 (가상환경 활성화 상태)
python3 fetch_nasdaq.py &

# 2. 디스플레이 컨트롤러 실행
./nasdaq_app
```

### 자동 실행 (Systemd 서비스 등록)
전원 연결 시 자동으로 작동하도록 설정하려면 제공된 `.service` 파일들을 `/etc/systemd/system/` 경로에 복사한 후 아래 명령을 수행합니다.
```bash
sudo systemctl daemon-reload
sudo systemctl enable nasdaq-fetch.service nasdaq-display.service
sudo systemctl start nasdaq-fetch.service nasdaq-display.service
```

## 📂 프로젝트 구조
- `fetch_nasdaq.py`: Yahoo Finance API 연동 및 데이터 가공 스크립트
- `nasdaq.cpp`: GPIO 제어 및 멀티플렉싱 디스플레이 제어 핵심 로직
- `sp500.txt`: 두 프로세스 간 데이터 통신을 위한 공유 파일
- `nasdaq-fetch.service`: 크롤러 백그라운드 서비스 설정 파일
- `nasdaq-display.service`: 디스플레이 제어 백그라운드 서비스 설정 파일

---
- **Author**: 마현호 (Hyeon-ho Ma)
- **Affiliation**: 경북대학교 컴퓨터학부 (Kyungpook National University, School of Computer Science and Engineering)
- **Contact**: akgusgh1234 (GitHub)
