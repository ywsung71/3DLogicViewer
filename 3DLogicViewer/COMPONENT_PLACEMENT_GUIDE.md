# 컴포넌트 배치 방법론 및 전략

## ?? 배치 전략 종류

### 1. **GRID (그리드 배치)**
```
목적: 일정한 간격으로 규칙적 배치
장점: 깔끔, 예측 가능, 자동화 용이
단점: 공간 활용도 낮음

설정:
├ spacing: 5.0mm (격자 간격)
├ offsetX: 10.0mm (시작 X)
├ offsetY: 10.0mm (시작 Y)
├ columns: 10 (열 개수)
└ rows: 8 (행 개수)

배치 패턴:
┌─────┬─────┬─────┬─────┐
│ R1  │ R2  │ R3  │ R4  │
├─────┼─────┼─────┼─────┤
│ C1  │ C2  │ C3  │ C4  │
├─────┼─────┼─────┼─────┤
│ U1  │ U2  │ J1  │ J2  │
└─────┴─────┴─────┴─────┘
```

### 2. **FUNCTIONAL (기능별 그룹화)**
```
목적: 회로 기능별로 영역 분할
장점: 논리적 구조, 디버깅 용이
단점: 영역 크기 불균형 가능

영역 분할:
┌──────────┬──────────┬──────────┐
│  Power   │  Signal  │  I/O     │
│  Supply  │  Process │  Interface│
│          │     │      │
│ LDO, Cap │ IC, R, C │ Connector│
└──────────┴──────────┴──────────┘
```

### 3. **THERMAL (열 관리 기반)**
```
목적: 발열 관리 최적화
장점: 열 분산, 안정성 향상
단점: 배선 복잡도 증가

배치 원칙:
- IC (발열 부품) → 중앙 배치
- Capacitor → IC 인접 배치
- Connector → 가장자리 배치

패턴:
     Connector
        ↑
R ← IC (중앙) → C
        ↓
     Passive

중심 IC 주변 반경 15mm에 수동소자 원형 배치
```

### 4. **SIGNAL_FLOW (신호 흐름 기반)**
```
목적: 신호 경로 최소화
장점: 배선 길이 단축, EMI 감소
단점: 레이아웃 제약 증가

흐름 순서:
Input → Power → Process → Output

┌──────────────────────────────┐
│ J1  │ Cap  │  IC  │  R  │ J2 │
│ IN  │ DEC  │ MCU  │ LED │OUT │
└──────────────────────────────┘
  ↓      ↓       ↓      ↓     ↓
단계1  단계2   단계3  단계4  단계5
```

### 5. **CIRCULAR (원형 배치)**
```
목적: 중심 주위 균등 분산
장점: 대칭적, 시각적으로 깔끔
단점: 공간 효율 낮음

패턴:
        R1
    C2      C1
      ●
 R2      (IC)      U1
    
    J1      C3
   R3

모든 컴포넌트가 중심으로부터 일정 거리(radius)
각도 = 360° / 컴포넌트 수
```

### 6. **UNIFORM (균등 분산)**
```
목적: PCB 전체 영역 균등 활용
장점: 공간 효율 최대화
단점: 논리적 그룹화 없음

알고리즘:
1. 컴포넌트 수 N
2. 격자 계산: cols = ceil(sqrt(N))
3. 행/열 간격 균등 분할

┌───┬───┬───┬───┐
│ R1│ C1│ U1│ J1│
├───┼───┼───┼───┤
│ R2│ C2│ D1│   │
└───┴───┴───┴───┘
```

## ?? 배치 기준 및 규칙

### 1. **간격 규칙** (Spacing Rules)
```cpp
// 최소 간격 (clearance)
ComponentType  Min Spacing
────────────────────────────
R/C (0402)     1.0mm
R/C (0805)     1.5mm
IC (QFN)       2.0mm
Connector      3.0mm

// 권장 간격
Recommended = Min * 1.5

// 계산식
distance = sqrt((x2-x1)² + (y2-y1)²)
required = (size1 + size2)/2 + clearance
```

### 2. **영역 배분** (Zone Allocation)
```cpp
// PCB를 기능별 영역으로 분할
Zone {
    name: "Power Section"
    x: 0, y: 0
    width: 30mm, height: 80mm
    allowedTypes: [CAPACITOR, IC(LDO)]
}

Zone {
    name: "Signal Section"
    x: 30, y: 0
  width: 40mm, height: 80mm
    allowedTypes: [IC, RESISTOR, CAPACITOR]
}

Zone {
    name: "I/O Section"
    x: 70, y: 0
    width: 30mm, height: 80mm
    allowedTypes: [CONNECTOR, LED]
}
```

### 3. **회전 규칙** (Rotation Rules)
```cpp
// 표준 회전각
0°   - 일반 수평 배치
90°  - 수직 배치
180° - 반전
270° - 역방향 수직

// 극성 부품 (IC, Connector)
- Pin 1 표시 기준
- 일관된 방향성 유지

// 수동소자
- 읽기 쉬운 방향
- 값 표시가 보이도록
```

## ?? 실제 배치 예시

### 예시 1: Arduino Nano 스타일
```
PCB: 45mm x 18mm

┌──────────────────────────────┐
│ J1         J2 │ ← USB, Header
│     [ATmega328P]             │ ← MCU 중앙
│  C1 C2    R1 R2        LED1  │ ← 수동소자
│  C3 C4    R3 R4        LED2  │
│         [16MHz]              │ ← Crystal
│ J3     J4 │ ← Header
└──────────────────────────────┘

배치 특징:
- MCU 중앙 배치
- 디커플링 캡 MCU 인접
- 크리스탈 MCU 옆
- 커넥터 4면 가장자리
```

### 예시 2: 전원 모듈
```
PCB: 50mm x 30mm

┌──────────────────────┐
│ J1  C1  [LDO]  C2  J2│
│ IN  →   →  →   → OUT│
│         R1│
│         LED         │
└──────────────────────┘

신호 흐름:
J1(Input) → C1(Filter) → LDO → C2(Output) → J2

배치 원리:
- 좌→우 신호 흐름
- 입력/출력 커패시터 IC 양옆
- 상태 LED 하단
```

### 예시 3: 센서 모듈
```
PCB: 20mm x 20mm (원형)

      [Sensor]
   R1    IC    R2
C1      C2
      [Conn]

방사형 배치:
- 센서 중앙
- 회로 주변 원형
- 커넥터 하단
```

## ?? 표준 패키지 크기

### SMT 저항/캐패시터
```
Package  Length  Width  Height
─────────────────────────────
0201     0.6mm   0.3mm  0.25mm
0402     1.0mm   0.5mm  0.35mm
0603     1.6mm   0.8mm  0.45mm
0805     2.0mm   1.25mm 0.5mm
1206     3.2mm   1.6mm  0.55mm
```

### IC 패키지
```
Package   Body Size  Pin Pitch
───────────────────────────────
SOT23     2.9x2.4mm    0.95mm
SOIC8     4.9x3.9mm    1.27mm
QFN16     4.0x4.0mm    0.65mm
QFN32     5.0x5.0mm    0.5mm
TQFP32    7.0x7.0mm  0.8mm
BGA64     5.0x5.0mm    0.5mm
```

### 커넥터
```
Type     Pitch   Size
─────────────────────────
Header 1x4  2.54mm  10.16mm
Header 2x5  2.54mm  12.7x10.16mm
JST-PH 2P   2.0mm   6.0mm
USB-C       -       9.0x7.5mm
```

## ?? 배치 최적화 기법

### 1. **배선 길이 최소화**
```cpp
// 총 배선 길이 계산
float totalLength = 0;
for (each net) {
    for (each connection) {
    totalLength += distance(pin1, pin2);
    }
}

// 최적화: Steepest Descent
while (improvement > threshold) {
    for (each component) {
        tryMove(comp, direction);
        if (totalLength < previous)
            accept();
     else
         reject();
    }
}
```

### 2. **밀집도 최적화**
```cpp
// 목표 밀집도: 40-60%
float density = usedArea / pcbArea;

if (density < 0.4)
    // 컴포넌트 더 모으기
    contractLayout();
else if (density > 0.6)
    // 컴포넌트 펼치기
    expandLayout();
```

### 3. **대칭 배치**
```cpp
// 전원 디커플링 캡
IC 기준 대칭 배치:
    C1  [IC]  C2
    ↑    ↓    ↑
   +3V3  GND +3V3

// 차동 신호
TX+ ??????????????? RX+
TX- ??????????????? RX-
동일 길이, 대칭
```

## ?? 사용 예제

### 기본 사용법
```cpp
CComponentPlacementGenerator generator;

// 1. PCB 크기 설정
generator.SetPCBSize(100.0f, 80.0f);

// 2. 배치 전략 선택
generator.SetStrategy(PlacementStrategy::THERMAL);

// 3. 컴포넌트 추가
generator.AddComponent("R1", "R0402", ComponentType::RESISTOR);
generator.AddComponent("C1", "C0402", ComponentType::CAPACITOR);
generator.AddComponent("U1", "QFN16", ComponentType::IC);
generator.AddComponent("J1", "HDR1X4", ComponentType::CONNECTOR);

// 4. 자동 배치 생성
generator.GeneratePlacement();

// 5. 결과 확인
const auto& placements = generator.GetPlacements();
for (const auto& comp : placements)
{
    // comp.x, comp.y, comp.rotation 사용
}

// 6. 통계 출력
CString stats = generator.GetStatistics();
```

### 그리드 배치 예제
```cpp
generator.SetStrategy(PlacementStrategy::GRID);

GridSettings grid;
grid.spacing = 5.0f;    // 5mm 간격
grid.offsetX = 10.0f;   // 좌측 여백
grid.offsetY = 10.0f;   // 하단 여백
grid.columns = 8;
grid.rows = 6;

generator.SetGridSettings(grid);
generator.GeneratePlacement();
```

### 영역 기반 배치 예제
```cpp
// 전원부 영역
PlacementZone powerZone;
powerZone.name = "Power";
powerZone.x = 0;
powerZone.y = 0;
powerZone.width = 30;
powerZone.height = 80;
powerZone.allowedType = ComponentType::CAPACITOR;
generator.AddPlacementZone(powerZone);

// 신호 처리 영역
PlacementZone signalZone;
signalZone.name = "Signal";
signalZone.x = 30;
signalZone.y = 0;
signalZone.width = 40;
signalZone.height = 80;
signalZone.allowedType = ComponentType::IC;
generator.AddPlacementZone(signalZone);
```

## ?? 설계 가이드라인

### DO (권장사항)
```
? IC 주변에 디커플링 캡 배치
? 신호 흐름에 따라 좌→우 배치
? 발열 부품은 분산 배치
? 커넥터는 PCB 가장자리
? 테스트 포인트 접근 용이하게
? 극성 부품 방향 일관성 유지
? 동일 값 부품은 그룹화
? 충분한 간격 확보
```

### DON'T (금지사항)
```
? IC 아래 비아 배치
? 발열 부품 집중 배치
? 긴 배선 경로
? 교차하는 고주파 신호
? 불필요한 회전
? 접근 불가능한 위치
? 기계적 간섭
? DRC 위반
```

## ?? 배치 품질 평가

### 지표
```
1. 배선 길이: 짧을수록 좋음
2. 밀집도: 40-60% 권장
3. 대칭성: 높을수록 좋음
4. 충돌: 0개
5. DRC 위반: 0개
6. 열 분산: 균등할수록 좋음
```

### 자동 평가
```cpp
// 품질 점수 계산
float score = 0.0f;

// 배선 길이 (40점)
score += 40 * (1.0f - totalWireLength / maxLength);

// 밀집도 (20점)
if (density >= 0.4f && density <= 0.6f)
    score += 20;

// 충돌 (20점)
if (CheckCollisions())
    score += 20;

// 대칭성 (20점)
score += 20 * symmetryFactor;

// 총점: 0-100
```

---

**구현 완료** ?
- 6가지 배치 전략
- 패키지 크기 데이터베이스
- 충돌 검사
- 통계 생성
- 최적화 프레임워크
