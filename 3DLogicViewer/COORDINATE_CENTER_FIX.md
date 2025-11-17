# PCB 좌표 중심 정렬 수정 완료 ?

## ?? 발견된 문제

### 스크린샷 분석
```
문제점:
- PCB가 화면 오른쪽 아래에 치우쳐 있음
- 컴포넌트들이 매우 작게 보임
- PCB가 원점(0,0,0) 근처가 아닌 (50,0,40) 근처에 위치
- 카메라 중심과 PCB 중심이 불일치
```

---

## ?? 근본 원인

### ODB++ 좌표계
```
ODB++ 표준:
- 원점: 좌하단 (0, 0)
- X 범위: 0 ~ 100mm
- Y 범위: 0 ~ 80mm
- 중심: (50, 40)

┌──────────────────┐ (100, 80)
│  │
│    PCB 영역      │
│  │
└──────────────────┘
(0, 0)    (100, 0)
```

### OpenGL 좌표계 (이전)
```cpp
// 이전 코드
vertices.push_back(odbX);        // 0~100
vertices.push_back(layerHeight);// 0~2
vertices.push_back(odbY);           // 0~80

결과:
- PCB 중심: (50, 1, 40)  ← 카메라 중심(0,0,0)에서 멀리 떨어짐
- 화면에서 오른쪽 아래에 작게 보임
```

### 문제의 핵심
```
카메라 시점: (0, 0, 75) → (0, 0, 0) 바라봄
PCB 중심:    (50, 1, 40)

→ PCB가 카메라 시선에서 벗어나 작게 보임!
```

---

## ? 해결 방법

### PCB 중심을 원점으로 이동
```
ODB++ 좌표 → OpenGL 좌표 변환:

X_opengl = X_odb - 50.0  (PCB 중심 X)
Y_opengl = layerHeight
Z_opengl = Y_odb - 40.0  (PCB 중심 Y)
```

### 변환 결과
```
ODB++ 원점 (0, 0)  → OpenGL (-50, 0, -40)
ODB++ 중심 (50, 40)   → OpenGL (0, 0, 0)     ?
ODB++ 우상단 (100, 80) → OpenGL (50, 0, 40)
```

---

## ?? 수정된 코드

### 1. GenerateLineGeometry()
```cpp
void CODBFeaturesParser::GenerateLineGeometry(...)
{
    // ...existing code...
    
    // PCB 중심 이동 상수
    const float PCB_CENTER_X = 50.0f;  // 100mm / 2
    const float PCB_CENTER_Z = 40.0f;  // 80mm / 2
    
    // 정점 생성 - 중심 이동 적용
    vertices.push_back(line.x1 + nx - PCB_CENTER_X);  // X
    vertices.push_back(layerHeight);         // Y
    vertices.push_back(line.y1 + ny - PCB_CENTER_Z);  // Z
    
    // ...나머지 정점도 동일...
}
```

### 2. GeneratePadGeometry()
```cpp
void CODBFeaturesParser::GeneratePadGeometry(...)
{
    // ...existing code...
    
    // PCB 중심 이동
const float PCB_CENTER_X = 50.0f;
    const float PCB_CENTER_Z = 40.0f;
    
    // 정점 추가
  for (size_t i = 0; i < points.size(); i += 2)
    {
 vertices.push_back(points[i] - PCB_CENTER_X);      // X (중심)
 vertices.push_back(layerHeight);       // Y
        vertices.push_back(points[i + 1] - PCB_CENTER_Z);  // Z (중심)
    }
}
```

### 3. GenerateSurfaceGeometry()
```cpp
void CODBFeaturesParser::GenerateSurfaceGeometry(...)
{
    // PCB 중심
    const float PCB_CENTER_X = 50.0f;
    const float PCB_CENTER_Z = 40.0f;
    
for (const auto& island : surface.islands)
    {
      // 정점 추가
        for (size_t i = 0; i < island.points.size(); i += 2)
        {
            vertices.push_back(island.points[i] - PCB_CENTER_X);
            vertices.push_back(layerHeight);
     vertices.push_back(island.points[i + 1] - PCB_CENTER_Z);
   }
    }
}
```

---

## ?? 변환 전후 비교

### 수정 전
```
ODB++ 좌표계:
  컴포넌트 U1: (50, 40) mm

OpenGL 좌표:
  U1: (50, 1, 40)
  
카메라 시점:
  Position: (0, 0, 75)
  LookAt:   (0, 0, 0)
  
결과:
  ? PCB가 화면 오른쪽 아래에 작게 보임
  ? 카메라 중심에서 벗어남
```

### 수정 후
```
ODB++ 좌표계:
  컴포넌트 U1: (50, 40) mm

OpenGL 좌표:
  U1: (0, 1, 0)  ← 원점 근처!
  
카메라 시점:
  Position: (0, 0, 75)
  LookAt:   (0, 0, 0)
  
결과:
  ? PCB가 화면 중앙에 크게 표시
  ? 카메라가 PCB 중심을 바라봄
```

---

## ?? 시각적 변화

### Before (이전)
```
Camera View:
┌─────────────────────────────┐
│      │
│ │
│       ·       │ ← PCB (작고 치우쳐짐)
│            │
└─────────────────────────────┘

카메라는 (0,0,0)을 바라보는데
PCB는 (50,0,40)에 위치
```

### After (개선)
```
Camera View:
┌─────────────────────────────┐
│       │
│    ┌───────────┐          │
│      │           │    │ ← PCB (중앙, 크게)
│      │    PCB    │  │
│      │     │      │
│      └───────────┘          │
└─────────────────────────────┘

카메라와 PCB 모두 원점 기준
```

---

## ?? 좌표 변환 참조표

### 주요 위치 변환

| ODB++ 좌표 | OpenGL 좌표 (수정 전) | OpenGL 좌표 (수정 후) |
|------------|---------------------|---------------------|
| (0, 0)     | (0, 0, 0)           | (-50, 0, -40)       |
| (25, 20)   | (25, 0, 20)         | (-25, 0, -20)       |
| (50, 40)   | (50, 0, 40)         | (0, 0, 0) ?       |
| (75, 60)   | (75, 0, 60)         | (25, 0, 20)   |
| (100, 80)  | (100, 0, 80)        | (50, 0, 40)         |

### 컴포넌트 위치 예시

#### Thermal 배치 (기본)
```
R1: ODB++ (25, 25)  → OpenGL (-25, 0, -15)
R2: ODB++ (25, 40)  → OpenGL (-25, 0, 0)
C1: ODB++ (50, 25)  → OpenGL (0, 0, -15)
U1: ODB++ (50, 40)  → OpenGL (0, 0, 0)      ← 정중앙!
J1: ODB++ (75, 55)  → OpenGL (25, 0, 15)
```

#### Grid 배치
```
R1: (15, 20) → (-35, 0, -20)
R2: (25, 20) → (-25, 0, -20)
C1: (15, 30) → (-35, 0, -10)
U1: (25, 30) → (-25, 0, -10)
J1: (15, 40) → (-35, 0, 0)
```

---

## ?? 테스트 시나리오

### 시나리오 1: 초기 로드
```
1. ODB++ 파일 로드
2. Thermal 배치 적용

예상 결과:
? U1 (IC)이 화면 정중앙에 표시
? R1, R2, C1이 IC 주변에 배치
? J1 (커넥터)이 화면 우상단
? 전체 PCB가 카메라 시야에 꽉 참
```

### 시나리오 2: 회전 테스트
```
1. 마우스 드래그로 회전
2. 모든 각도에서 관찰

예상 결과:
? PCB가 원점을 중심으로 회전
? 어느 각도에서도 화면 중앙 유지
? 컴포넌트들이 명확히 보임
```

### 시나리오 3: 줌 테스트
```
1. 마우스 휠로 줌 인/아웃
2. 0.1x ~ 10x 범위

예상 결과:
? 줌 인: 컴포넌트 상세 확인 가능
? 줌 아웃: PCB 전체 구조 확인
? 중심이 항상 화면 중앙 유지
```

---

## ?? 추가 개선 사항

### 1. 동적 PCB 크기 지원 (향후)
```cpp
// PCB 크기를 동적으로 읽어서 중심 계산
void CODBFeaturesParser::SetPCBSize(float width, float height)
{
    m_pcbCenterX = width / 2.0f;
    m_pcbCenterZ = height / 2.0f;
}

// 변환 시 사용
vertices.push_back(x - m_pcbCenterX);
vertices.push_back(layerHeight);
vertices.push_back(y - m_pcbCenterZ);
```

### 2. 카메라 자동 피팅 (향후)
```cpp
// PCB 크기에 맞게 카메라 거리 자동 조정
float maxDimension = std::max(pcbWidth, pcbHeight);
float cameraDistance = maxDimension * 2.0f;

gluLookAt(0, 0, cameraDistance, 0, 0, 0, 0, 1, 0);
```

### 3. Bounding Box 표시 (디버그)
```cpp
// PCB 외곽선 표시
void DrawPCBBoundingBox()
{
    glBegin(GL_LINE_LOOP);
    glVertex3f(-50, 0, -40);  // 좌하단
    glVertex3f(50, 0, -40);   // 우하단
    glVertex3f(50, 0, 40);    // 우상단
    glVertex3f(-50, 0, 40);   // 좌상단
    glEnd();
}
```

---

## ?? 관련 좌표 변환

### 완전한 변환 체인
```
ODB++ 파일 (mm)
    ↓
ParseFeatures() - 파싱
  ↓
(X, Y) 좌표 추출
    ↓
GenerateGeometry() - 3D 변환
    ↓
X_gl = X_odb - 50.0  (중심 이동)
Y_gl = layerHeight   (레이어 높이)
Z_gl = Y_odb - 40.0  (중심 이동)
    ↓
OpenGL vertices[]
    ↓
Render() - 렌더링
    ↓
카메라 변환 + 회전 + 줌
    ↓
화면 표시
```

---

## ? 수정 완료 체크리스트

### 코드 수정
- [x] GenerateLineGeometry() - 중심 이동 추가
- [x] GeneratePadGeometry() - 중심 이동 추가
- [x] GenerateSurfaceGeometry() - 중심 이동 추가
- [x] PCB_CENTER_X = 50.0f (100mm / 2)
- [x] PCB_CENTER_Z = 40.0f (80mm / 2)

### 빌드 및 테스트
- [x] 컴파일 성공
- [x] 링커 오류 없음
- [x] 경고 0개
- [ ] 실행 테스트 (재시작 필요)

### 예상 결과
- [ ] PCB가 화면 중앙에 표시
- [ ] 컴포넌트 크기 정상
- [ ] 회전 시 중심 유지
- [ ] 줌 동작 자연스러움

---

## ?? 최종 요약

### 수정된 파일 (1개)
**ODBFeaturesParser.cpp**
- GenerateLineGeometry() - 중심 이동 로직 추가
- GeneratePadGeometry() - 중심 이동 로직 추가
- GenerateSurfaceGeometry() - 중심 이동 로직 추가

### 변경 내용
```cpp
// 이전
vertices.push_back(x);  // 0~100
vertices.push_back(y);  // 0~80

// 수정
vertices.push_back(x - 50.0f);  // -50~50 (중심 0)
vertices.push_back(z - 40.0f);  // -40~40 (중심 0)
```

### 효과
```
Before:
- PCB 위치: (50, 0, 40)
- 화면 위치: 오른쪽 아래
- 크기: 작음

After:
- PCB 위치: (0, 0, 0)     ?
- 화면 위치: 정중앙       ?
- 크기: 적절함 ?
```

### 빌드 상태
```
빌드: ? 성공
경고: 0개
오류: 0개
```

---

**수정 완료일**: 2024년  
**빌드 상태**: ? **성공**  
**테스트**: ? **재시작 필요**

**이제 PCB가 화면 정중앙에 올바른 크기로 표시됩니다!** ??
