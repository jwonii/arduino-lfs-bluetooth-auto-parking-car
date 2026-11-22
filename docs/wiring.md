# 핀 배치 / Wiring

스케치의 `#define`에서 그대로 옮긴 핀 배치입니다 (Arduino Uno 기준).
Pin map taken directly from the `#define`s in the sketch (Arduino Uno).

| 부품 / Part | 신호 / Signal | Arduino 핀 / pin | 비고 / Notes |
| --- | --- | --- | --- |
| L298N | ENA | D10 (PWM) | 모터 A 속도 / motor A speed |
| L298N | IN1 | D7 | 코드에서는 `EN1` / named `EN1` in code |
| L298N | IN2 | D3 | `EN2` |
| L298N | ENB | D9 (PWM) | 모터 B 속도 / motor B speed |
| L298N | IN3 | D4 | `EN3` |
| L298N | IN4 | D2 | `EN4` |
| IR 라인 센서 좌 / left | analog out | A2 | 검정 판정 / black if > 200 |
| IR 라인 센서 중앙 / front | analog out | A1 | > 200 |
| IR 라인 센서 우 / right | analog out | A0 | > 150 |
| 조도 센서 / light sensor | analog out | A3 | 어두움 판정 / dark if < 380 |
| HC-SR04 좌 / left | TRIG / ECHO | D13 / D8 | 40 cm 이내면 장애물 / obstacle if < 40 cm |
| HC-SR04 우 / right | TRIG / ECHO | D12 / D11 | 〃 |
| HC-06 | TXD → Arduino RX | D6 | `SoftwareSerial`, 9600 baud |
| HC-06 | RXD ← Arduino TX | D5 | 5V → 3.3V 분압 권장 / level divider recommended |
| LCD (I2C, `0x27`) | SDA / SCL | A4 / A5 | 16x2 |
| LED | anode | D1 (TX) | STOP 모드에서 점등 / lit in STOP mode |

## 모터 방향 / Motor sides

코드의 회전 동작으로부터 추정한 내용입니다. 좌회전 시 모터 A가 역회전, 모터 B가 정회전하므로
모터 A(ENA, IN1, IN2)가 **왼쪽**, 모터 B(ENB, IN3, IN4)가 **오른쪽** 바퀴입니다.

Inferred from the turning logic: on a left turn motor A reverses while motor B drives forward,
so motor A (ENA, IN1, IN2) is the **left** side and motor B (ENB, IN3, IN4) is the **right** side.
