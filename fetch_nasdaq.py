import yfinance as yf
import time
from datetime import datetime, timezone

def fetch_and_save():
    print("S&P 500 크롤러 시작 (상승/하락 부호 탑재)...")
    while True:
        try:
            ticker = yf.Ticker("^GSPC")
            # 1분 단위 최신 데이터
            data = ticker.history(period="1d", interval="1m")
            
            if not data.empty:
                last_trade_time = data.index[-1]
                now = datetime.now(timezone.utc)
                
                # 15분 이상 지연 시 휴장 처리
                time_diff = (now - last_trade_time).total_seconds()
                
                if time_diff > 900:
                    with open("sp500.txt", "w") as f:
                        f.write("OFF")
                    print(f"[휴장 상태] 디스플레이 끄기 신호 전송 ({now.strftime('%H:%M:%S')})")
                else:
                    current_price = data['Close'].iloc[-1]
                    
                    # 전일 종가(Previous Close) 가져오기
                    try:
                        prev_close = ticker.fast_info['previousClose']
                    except:
                        prev_close = data['Open'].iloc[0] # 실패 시 오늘 장 시작가 기준
                        
                    #부호 판별 로직
                    sign = "+" if current_price >= prev_close else "-"
                    
                    # 파일에 쓸 문자열 조합
                    price_str = f"{sign}{current_price:.2f}"
                    
                    with open("sp500.txt", "w") as f:
                        f.write(price_str)
                        
                    print(f"[장중 거래중] 상태: {sign} / 지수: {current_price:.2f}")
                    
        except Exception as e:
            print(f"데이터 가져오기 실패: {e}")
            
        time.sleep(10)

if __name__ == "__main__":
    fetch_and_save()