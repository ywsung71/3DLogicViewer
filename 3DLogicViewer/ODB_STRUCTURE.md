# ODB++ 파일 구조 상세 분석

## ODB++ 디렉토리 구조

```
ODB++_Directory/
├── matrix/
│   └── matrix      # 레이어 스택업 정보
├── steps/
│   └── [step_name]/
│       ├── profile         # PCB 외곽선 정보
│       ├── stephdr         # Step 헤더 정보
│  ├── layers/
│   │   └── [layer_name]/
│       │       ├── features    # 기하학적 요소들 (선, 패드, 서페이스 등)
│       │       ├── components# 컴포넌트 배치 정보
│       │       ├── attrlist    # 속성 목록
│       │       └── tools       # 도구(aperture) 정의
│       ├── eda/
│   │   └── data            # EDA 관련 데이터
│       └── netlist/
│     └── [netlist_name]  # 네트리스트 정보
├── fonts/
│   └── [font files]        # 폰트 정의
├── symbols/
│   └── [symbol files]      # 심볼 정의
└── wheels/
    └── [wheel files]       # Aperture(도구) 정의

```

## 주요 파일 포맷

### 1. matrix 파일
레이어 스택업 구조를 정의합니다.

```
#
# Layer matrix
#
LAYER [layer_name] [layer_type] [polarity] [context]
```

**Layer Types:**
- SIGNAL: 신호 레이어
- POWER_GROUND: 전원/접지 레이어
- SOLDER_MASK: 솔더 마스크
- SILK_SCREEN: 실크 스크린
- DRILL: 드릴 레이어
- ROUT: 라우팅 레이어
- DOCUMENT: 문서 레이어

**Polarity:**
- POSITIVE: 양극성
- NEGATIVE: 음극성

**Context:**
- BOARD: PCB 레이어
- MISC: 기타

### 2. features 파일
기하학적 요소들을 정의합니다.

```
#
# Features file
#
# 선 (Line)
L [x1] [y1] [x2] [y2] [symbol_name] [polarity] [attributes]

# 패드 (Pad)
P [x] [y] [symbol_name] [polarity] [angle] [mirror] [attributes]

# 아크 (Arc)
A [x_start] [y_start] [x_end] [y_end] [x_center] [y_center] [symbol_name] [polarity] [attributes]

# 서페이스 (Surface/Polygon)
S [polarity] [dcode] [attributes]
OB [x] [y] [...]  # Polygon boundary
OE           # End of polygon

# 텍스트
T [x] [y] [font] [polarity] [mirror] [text_string] [attributes]
```

### 3. components 파일
컴포넌트 배치 정보를 정의합니다.

```
#
# Components file
#
CMP [comp_num]
  PKG [package_name]
  PRP [property_name] [property_value]
  TOP [x] [y] [rotation] [mirror]  # 상단 배치
  BOT [x] [y] [rotation] [mirror]  # 하단 배치
  TOPP [pin_num] [x] [y]  # 상단 핀 위치
  BOTP [pin_num] [x] [y]   # 하단 핀 위치
ECMP

# 속성 예시:
# PRP .comp_mount_type SMT
# PRP .comp_part_number R0402
# PRP .comp_value 10K
```

### 4. stephdr 파일
Step 헤더 정보를 정의합니다.

```
#
# Step header
#
UNITS [MM|INCH]
PROFILE [profile_name]
X_DATUM 0
Y_DATUM 0
X_SIZE [width]
Y_SIZE [height]
```

### 5. profile 파일
PCB 외곽선을 정의합니다.

```
#
# Profile
#
S 1 0         # Start surface
OB [x1] [y1]   # Outline begin
OI [x2] [y2] [xc] [yc]   # Outline arc
OS [x3] [y3]             # Outline segment
OE # Outline end
```

### 6. attrlist 파일
속성 목록을 정의합니다.

```
#
# Attribute list
#
@[attr_name]
  T=STRING|FLOAT|INTEGER|OPTION
  V=[default_value]
  O=[option1],[option2],...
```

### 7. netlist 파일
네트 연결 정보를 정의합니다.

```
#
# Netlist
#
$[net_name]
  C [comp_num] [pin_num]
  F [feature_id]
$

# 예시:
$GND
  C U1 7
  C R1 1
  C C1 2
$
```

## ODB++ 좌표계

- 원점: 좌하단 (0, 0)
- X축: 오른쪽으로 증가
- Y축: 위쪽으로 증가
- 단위: mm 또는 inch (stephdr에 명시)
- 회전: 반시계 방향 (도 단위)

## 파싱 우선순위

1. **matrix**: 레이어 스택업 구조 파악
2. **stephdr**: 단위, PCB 크기 정보
3. **profile**: PCB 외곽선
4. **features**: 각 레이어의 기하학적 요소
5. **components**: 컴포넌트 배치 및 핀 정보
6. **netlist**: 네트 연결 정보

## 컴포넌트 정보 추출

### 필요한 정보:
1. **식별 정보**
   - 컴포넌트 번호 (CMP)
   - 패키지 이름 (PKG)
   - 부품 번호 (Part Number)
   - 값 (Value)

2. **배치 정보**
   - 위치 (X, Y)
   - 회전 (Rotation)
   - 면 (Top/Bottom)
   - 미러링 여부

3. **핀 정보**
   - 핀 번호
   - 핀 위치 (X, Y)
   - 핀 넷 연결

4. **시각화 정보**
   - 패키지 크기
   - 패드 형상
   - 실크 스크린

## 참고사항

- ODB++ 7.0 표준 기준
- 모든 좌표는 밀리미터 또는 인치 단위
- 속성 이름은 `.`으로 시작하는 것이 표준
- 주석은 `#`으로 시작
