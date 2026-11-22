# 상태 머신 / State machine

`loop()`는 매 반복마다 ① 블루투스 명령 처리 → ② LCD 갱신 → ③ 현재 모드의 상태 갱신 → ④ 모터 구동 순으로 실행됩니다.

Each pass of `loop()` runs: ① handle Bluetooth command → ② update LCD → ③ update the state for the current mode → ④ drive the motors.

주행 상태 / driving states: `FORWARD`, `TURN_LEFT`, `TURN_RIGHT`, `U_TURN`, `TURN`, `STOP`, `PARK`

| 모드 / Mode | 직진 속도 / speed (PWM) | 회전 속도 / turn speed (PWM) |
| --- | --- | --- |
| LFS | 170 | 220 |
| Detection | 160 | 190 |
| Parking | 120 | 180 |

회전은 좌우 바퀴를 반대로 돌리는 제자리 회전입니다. / Turns are pivot turns (wheels driven in opposite directions).

## LFS

`L`, `F`, `R` = 좌 / 중앙 / 우 IR 센서가 검은 선 위에 있음. / left, front, right IR sensor is over the line.

| 현재 상태 / From | 조건 / Condition | 다음 상태 / To |
| --- | --- | --- |
| (모든 상태 / any) | 조도 센서 어두움 / light sensor dark | `STOP` |
| `STOP` | 다시 밝아짐 / bright again | `FORWARD` |
| `FORWARD` | `L` | `TURN_LEFT` |
| `FORWARD` | `!L && !F && R` | `TURN_RIGHT` |
| `FORWARD` | `!L && !F && !R` (선 끝 / dead end) | `U_TURN` |
| `TURN_LEFT` | `F && !L` | `FORWARD` |
| `TURN_RIGHT` | `F && !R` | `FORWARD` |
| `U_TURN` | `F` | `FORWARD` |

좌회전 우선 규칙이며, U턴은 마지막으로 회전했던 방향으로 돕니다.
Left turns take priority, and a U-turn spins in the direction of the most recent turn.

## Detection

주차 구역은 중앙선과 4개의 교차점으로 이루어지며, 각 교차점의 좌우에 한 칸씩 총 8칸이 있습니다.
The parking lane is a centre line with 4 junctions; each junction has one slot on either side, 8 in total.

```
        ← 좌 left     우 right →
교차점 junction 4:  [4] ──┼── [8]
교차점 junction 3:  [3] ──┼── [7]
교차점 junction 2:  [2] ──┼── [6]
교차점 junction 1:  [1] ──┼── [5]
                          │
                        출발 start
```

1. 교차점(`F`와 `L` 또는 `R`이 동시에 검정)을 지날 때마다 위치를 1 증가시키고, 420 ms 뒤 좌우 초음파 거리를 측정합니다. 40 cm 이내면 해당 칸에 장애물이 있는 것으로 기록합니다.
2. 4번 교차점을 지나 선이 끝나면, 출발부터 걸린 시간(`TimeGap`)을 저장하고 U턴합니다.
3. 돌아오는 동안에는 탐지하지 않습니다. 경과 시간이 `TimeGap × 2 + 4초`를 넘으면 출발점에 돌아온 것으로 보고, 번호가 가장 작은 빈 칸을 목표로 정한 뒤 **Parking** 모드로 전환합니다.

---

1. At every junction (`F` together with `L` or `R`) the position counter increases, and 420 ms later both ultrasonic distances are measured. Anything closer than 40 cm marks that slot as occupied.
2. When the line ends after junction 4, the time since the start (`TimeGap`) is stored and the car makes a U-turn.
3. Nothing is measured on the way back. Once the elapsed time exceeds `TimeGap × 2 + 4 s`, the car assumes it is back at the start, picks the lowest-numbered empty slot as the target and switches to **Parking** mode.

## Parking

1. LCD에 장애물이 있는 칸의 위치를 표시하고 5초간 정지합니다.
2. 제자리에서 돌아 다시 주차 구역 방향의 선을 찾습니다.
3. 교차점을 세며 직진하다가 목표 교차점에서 좌회전(1~4번 칸) 또는 우회전(5~8번 칸)합니다.
4. 회전 후 3.5초가 지나고 선이 끝나면 `PARK` 상태로 정지합니다.

---

1. The LCD shows which slots are occupied and the car waits 5 seconds.
2. It spins in place until it finds the line facing the parking lane again.
3. It drives forward counting junctions, then turns left (slots 1–4) or right (slots 5–8) at the target junction.
4. Once 3.5 seconds have passed since the turn and the line ends, it stops in the `PARK` state.
