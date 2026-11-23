# Arduino LFS · Bluetooth · Autonomous Parking Car

[한국어](#한국어) | [English](#english)

| 장애물 탐지 → 자율 주차 (Detection → Parking) | 라인 트레이싱 (LFS) |
| :---: | :---: |
| ![Detection and parking demo](media/detection-parking.gif) | ![Line following demo](media/lfs.gif) |
| [원본 영상 / full video](media/detection-parking.mp4) | [원본 영상 / full video](media/lfs.mp4) |

GIF는 3배속입니다. / GIFs are played at 3x speed.

---

## 한국어

### 개요

2024년 2학기 「창의공학설계」 수업의 팀 프로젝트(Team 28)로 만든 아두이노 자율주행 RC카입니다.
검은 선을 따라 주행하고(LFS), 블루투스로 모드를 전환하며, 주차 구역 8칸을 초음파 센서로 탐지한 뒤 비어 있는 칸에 스스로 주차합니다.

> **코드에 대하여**
> [`team28_project_code-1.ino`](team28_project_code-1/team28_project_code-1.ino)는 2024년 12월 제출 당시의 코드 그대로이며, 한 글자도 수정하지 않았습니다. 코드는 모두 제가 직접, AI 도구의 도움 없이 작성했습니다.
> 이 README와 `docs/` 문서는 2026년 11월에 저장소를 정리하면서 AI(Claude)의 도움을 받아 추가한 것입니다.

### 동작 모드

| 모드 | 진입 방법 | 동작 |
| --- | --- | --- |
| **LFS** | 블루투스 `0` (전원 인가 시 기본값) | IR 센서 3개로 라인 트레이싱. 조도 센서가 어두움을 감지하면 정지 |
| **STOP** | 블루투스 `1` | 모터 정지, LED 점등 |
| **Detection** | 블루투스 `2` | 주차 구역을 왕복하며 좌우 초음파 센서로 8칸의 장애물 유무 기록 |
| **Parking** | Detection 종료 후 자동 전환 | LCD에 장애물 위치 표시 → 첫 번째 빈 칸으로 이동해 주차 |

현재 모드는 16x2 I2C LCD에 표시됩니다. 자세한 상태 전이는 [docs/state-machine.md](docs/state-machine.md)를 참고하세요.

### 하드웨어

- Arduino Uno
- L298N 모터 드라이버 + DC 모터 (4륜 차체)
- IR 라인 센서 3개 (좌 / 중앙 / 우)
- HC-SR04 초음파 센서 2개 (좌 / 우)
- HC-06 블루투스 모듈
- 조도 센서
- 16x2 I2C LCD (주소 `0x27`)
- LED 1개

핀 배치는 [docs/wiring.md](docs/wiring.md)에 정리했습니다.

### 빌드 및 업로드

1. Arduino IDE에서 `team28_project_code-1/team28_project_code-1.ino`를 엽니다.
2. 라이브러리 매니저에서 `LiquidCrystal_I2C`를 설치합니다. (`SoftwareSerial`은 기본 포함)
3. 보드를 **Arduino Uno**로 선택하고 업로드합니다.
   - D1(TX) 핀에 LED가 연결되어 있으므로, 업로드가 실패하면 LED를 잠시 분리하세요.
4. 스마트폰 블루투스 시리얼 앱으로 HC-06에 연결(9600 baud)한 뒤 `0`, `1`, `2`를 전송해 모드를 바꿉니다.

### 알려진 한계

코드를 원본 그대로 보존하기 위해 고치지 않고 기록만 해 둡니다.

- LED가 하드웨어 시리얼 TX 핀(D1)에 연결되어 있어 `Serial` 디버깅을 함께 쓸 수 없습니다. (디버그 출력이 모두 주석 처리된 이유)
- `pulseIn()`에 타임아웃이 없어, 에코가 돌아오지 않으면 최대 1초간 루프가 멈춥니다.
- 모드를 `String` 비교로 구분합니다. `enum`이 더 가볍고 안전합니다.
- 센서 임계값, 속도, `delay()` 시간은 당시 트랙과 배터리 상태에 맞춰 손으로 튜닝한 값이라 다른 환경에서는 재조정이 필요합니다.
- 주차 구역은 4개 교차점 × 좌우 = 8칸 구조로 고정되어 있습니다.

### 팀

Team 28 (창의공학설계, 2024년 2학기). 소프트웨어(이 저장소의 코드)는 남재원이 작성했습니다.

---

## English

### Overview

An Arduino self-driving RC car built as a team project (Team 28) for the course 창의공학설계 (Creative Engineering Design) in the 2024 fall semester.
It follows a black line (LFS), switches modes over Bluetooth, scans eight parking slots with ultrasonic sensors, and then parks itself in an empty slot.

> **About the code**
> [`team28_project_code-1.ino`](team28_project_code-1/team28_project_code-1.ino) is exactly the code submitted in December 2024; not a single character has been changed. I wrote all of it myself, without any AI assistance.
> This README and the files in `docs/` were added in November 2026, when I organized the repository, with help from AI (Claude).

### Modes

| Mode | How to enter | Behaviour |
| --- | --- | --- |
| **LFS** | Bluetooth `0` (default at power-on) | Line following with three IR sensors. Stops while the light sensor reads dark |
| **STOP** | Bluetooth `1` | Motors off, LED on |
| **Detection** | Bluetooth `2` | Drives down the parking lane and back, recording which of the 8 slots hold an obstacle using the left/right ultrasonic sensors |
| **Parking** | Automatic after Detection | Shows obstacle locations on the LCD, then drives to the first empty slot and parks |

The current mode is shown on a 16x2 I2C LCD. See [docs/state-machine.md](docs/state-machine.md) for the state transitions.

### Hardware

- Arduino Uno
- L298N motor driver + DC motors (4-wheel chassis)
- 3 IR line sensors (left / front / right)
- 2 HC-SR04 ultrasonic sensors (left / right)
- HC-06 Bluetooth module
- Light sensor
- 16x2 I2C LCD (address `0x27`)
- 1 LED

The pin map is in [docs/wiring.md](docs/wiring.md).

### Build and upload

1. Open `team28_project_code-1/team28_project_code-1.ino` in the Arduino IDE.
2. Install `LiquidCrystal_I2C` from the Library Manager. (`SoftwareSerial` ships with the IDE.)
3. Select **Arduino Uno** and upload.
   - The LED sits on D1 (TX); if the upload fails, disconnect it temporarily.
4. Connect to the HC-06 with a Bluetooth serial app (9600 baud) and send `0`, `1` or `2` to switch modes.

### Known limitations

These are documented rather than fixed, to keep the code as originally written.

- The LED is on the hardware serial TX pin (D1), so `Serial` debugging cannot be used at the same time. (This is why all debug prints are commented out.)
- `pulseIn()` has no timeout, so a missing echo blocks the loop for up to one second.
- Modes are distinguished by `String` comparison; an `enum` would be lighter and safer.
- Sensor thresholds, speeds and `delay()` times were hand-tuned for the track and battery at the time and need retuning elsewhere.
- The parking lane layout is fixed: 4 junctions × left/right = 8 slots.

### Team

Team 28 (창의공학설계 / Creative Engineering Design, 2024 fall semester). The software (the code in this repository) was written by Jay Won Nam.
