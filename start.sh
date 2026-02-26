#!/bin/bash

# 스크립트가 있는 프로젝트 폴더로 위치 이동
cd "$(dirname "$0")"

echo "==== NASDAQ 실시간 모니터링 시스템 시작 ===="

# 프로그램 종료(Ctrl+C) 시 작동할 트랩(Trap) 설정
# C++ 프로그램이 꺼지면 뒤에서 돌고 있는 파이썬 크롤러도 함께 종료시킵니다.
trap 'echo -e "\n시스템을 종료합니다..."; kill $PYTHON_PID 2>/dev/null; exit 0' SIGINT SIGTERM

# 1. 파이썬 가상환경 활성화 및 크롤러 백그라운드 실행
if [ -d "nasdaq_env" ]; then
    source nasdaq_env/bin/activate
else
    echo "가상환경(nasdaq_env)이 없습니다. README를 참고하여 설치해 주세요."
    exit 1
fi

python3 fetch_nasdaq.py &
PYTHON_PID=$!
echo "[1/2] 주가 데이터 크롤러 실행 완료 (PID: $PYTHON_PID)"

# 2. C++ 디스플레이 프로그램 실행 (컴파일된 파일이 없으면 자동 컴파일)
if [ ! -f "nasdaq_app" ]; then
    echo "nasdaq_app 파일이 없습니다. 컴파일을 진행합니다..."
    g++ -o nasdaq_app nasdaq.cpp -lgpiodcpp -lpthread
fi

echo "[2/2] 디스플레이 컨트롤러 시작 (종료하려면 Ctrl+C를 누르세요)"
./nasdaq_app

# 메인 프로세스가 어떠한 이유로 탈출했을 경우를 대비한 종료 처리
kill $PYTHON_PID 2>/dev/null
