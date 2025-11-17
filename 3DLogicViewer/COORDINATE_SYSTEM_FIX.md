# 좌표계 문제 분석 및 수정

## ?? 문제 발견

### ODB++ 표준 좌표계
```
Y축 (수직)
↑
│
│ PCB 영역
│
└────────→ X축 (수평)
(0,0)

- 원점: 좌하단 (Left-Bottom)
- X축: 오른쪽으로 증가 (수평, Horizontal)
- Y축: 위쪽으로 증가 (수직, Vertical)
- 단위: mm
```

### 현재 구현의 문제점

#### 1. **PCB 크기 변수명 혼동**
```cpp
// ComponentPlacementGenerator.cpp
CComponentPlacementGenerator::CComponentPlacementGenerator()
    : m_pcbWidth(100.0f)   // X축 (수평)
    , m_pcbHeight(80.0f)   // Y축 (수직)
```

**문제**: 
- `width`와 `height`가 X/Y와 일치하지만
- 일부 알고리즘에서 `width`를 수직처럼 사용

#### 2. **GRID 배치 좌표 문제**
```cpp
bool CComponentPlacementGenerator::PlaceGrid()
{
    for (auto& comp : m_components)
    {
        int row = index / m_gridSettings.columns;
    int col = index % m_gridSettings.columns;

      comp.x = m_gridSettings.offsetX + col * m_gridSettings.spacing;  // ? 맞음
        comp.y = m_gridSettings.offsetY + row * m_gridSettings.spacing;  // ? 맞음
    }
}
```
**상태**: ? 정상

#### 3. **THERMAL 배치 좌표 문제**
```cpp
bool CComponentPlacementGenerator::PlaceThermal()
{
    float centerX = m_pcbWidth / 2.0f;   // 50.0 (수평 중심)
    float centerY = m_pcbHeight / 2.0f;  // 40.0 (수직 중심)
    
    // 수동소자를 IC 주변에 원형으로 배치
    for (auto* passive : passives)
    {
        float angle = 2.0f * M_PI * passiveIndex / passives.size();
      passive->x = centerX + radius * std::cos(angle);  // ? X = 수평
    passive->y = centerY + radius * std::sin(angle);  // ? Y = 수직
    }
}
```
**상태**: ? 정상 (삼각함수 사용 올바름)

#### 4. **SIGNAL_FLOW 배치 문제**
```cpp
bool CComponentPlacementGenerator::PlaceSignalFlow()
{
    float stepX = (m_pcbWidth - 2 * margin) / 4.0f;   // X축 단계
    
    for (auto& stage : stages)
    {
float x = margin + stage.first * stepX;      // ? X = 수평 위치
   
        for (auto* comp : stage.second)
    {
            float y = margin + index * 10.0f;        // ? Y = 수직 위치
            if (y > m_pcbHeight - margin)            // ? Y 경계 확인
   y = m_pcbHeight / 2.0f + (index % 2) * 10.0f;
            
   comp->x = x;   // 좌→우 흐름
     comp->y = y;   // 위아래 배치
        }
 }
}
```
**상태**: ? 정상 (좌→우 흐름 올바름)

#### 5. **FUNCTIONAL 배치 - ?? 문제 발견!**
```cpp
bool CComponentPlacementGenerator::PlaceFunctional()
{
    float zoneWidth = m_pcbWidth / typeGroups.size();  // X축을 영역으로 분할
    
    for (auto& group : typeGroups)
    {
      float zoneX = zoneIndex * zoneWidth;           // X 위치
  
        for (auto* comp : group.second)
   {
         float offsetY = 10.0f + compIndex * 5.0f;  // Y 위치
            comp->x = zoneX + zoneWidth / 2;           // ? X = 영역 중앙
            comp->y = offsetY;          // ?? 문제: Y가 하단에 몰림
        }
    }
}
```

**문제점**:
- Y 좌표가 `10.0f + compIndex * 5.0f`로 시작
- 컴포넌트가 많으면 Y가 PCB 상단을 초과할 수 있음
- 영역 높이를 고려하지 않음

#### 6. **CIRCULAR 배치 - ?? 주의 필요**
```cpp
bool CComponentPlacementGenerator::PlaceCircular()
{
    float radius = (std::min)(m_pcbWidth, m_pcbHeight) * 0.35f;
    
    for (auto& comp : m_components)
 {
        float angle = 2.0f * M_PI * index / m_components.size();
        
        comp.x = centerX + radius * std::cos(angle);  // ? X
        comp.y = centerY + radius * std::sin(angle);  // ? Y
        comp.rotation = (angle * 180.0f / M_PI) + 90.0f;  // ?? 회전 검토 필요
 }
}
```

**문제점**:
- `std::min(width, height) * 0.35f` 사용
- PCB가 100x80이면 radius = 80 * 0.35 = 28mm
- 이는 실제로 **수직 범위(height)를 기준**으로 함
- X축(width=100)을 기준으로 해야 더 안전

---

## ?? 수정 사항

### 1. FUNCTIONAL 배치 수정
```cpp
bool CComponentPlacementGenerator::PlaceFunctional()
{
    // 기능별 그룹화 배치
    std::map<ComponentType, std::vector<ComponentPlacement*>> typeGroups;
    
    for (auto& comp : m_components)
    {
    typeGroups[comp.type].push_back(&comp);
    }
    
    // 각 타입별로 영역 할당
    float zoneWidth = m_pcbWidth / typeGroups.size();
  int zoneIndex = 0;
    
    for (auto& group : typeGroups)
    {
        float zoneX = zoneIndex * zoneWidth;
        int compIndex = 0;
  int compsInZone = group.second.size();
      
    // Y 간격 계산 (PCB 높이를 고려)
    float margin = 10.0f;
   float availableHeight = m_pcbHeight - 2 * margin;
        float spacing = (compsInZone > 1) ? 
            availableHeight / (compsInZone - 1) : 0.0f;
        
        for (auto* comp : group.second)
        {
         comp->x = zoneX + zoneWidth / 2.0f;  // 영역 중앙
  
            // Y 좌표를 PCB 높이 내에서 균등 분산
            if (compsInZone == 1)
    comp->y = m_pcbHeight / 2.0f;  // 중앙
      else
                comp->y = margin + compIndex * spacing;
    
    comp->rotation = 0.0f;
        compIndex++;
  }
        
        zoneIndex++;
    }
    
    return true;
}
```

### 2. CIRCULAR 배치 수정
```cpp
bool CComponentPlacementGenerator::PlaceCircular()
{
    float centerX = m_pcbWidth / 2.0f;   // 50.0mm
    float centerY = m_pcbHeight / 2.0f;  // 40.0mm
    
    // 안전한 반지름 계산: 더 작은 축의 35%
    float safeRadius = (std::min)(m_pcbWidth, m_pcbHeight) * 0.35f;
    
    // 하지만 양쪽 마진 고려
    float marginX = 10.0f;
    float marginY = 10.0f;
    float maxRadiusX = (m_pcbWidth / 2.0f) - marginX;// 40mm
    float maxRadiusY = (m_pcbHeight / 2.0f) - marginY;  // 30mm
    
    // 실제 사용할 반지름 (더 작은 값)
    float radius = (std::min)((std::min)(maxRadiusX, maxRadiusY), safeRadius);
    
    int index = 0;
    for (auto& comp : m_components)
{
      float angle = 2.0f * M_PI * index / m_components.size();
        
      comp.x = centerX + radius * std::cos(angle);  // X축 (수평)
        comp.y = centerY + radius * std::sin(angle);  // Y축 (수직)
        
        // 회전: 중심을 향하도록
        comp.rotation = (angle * 180.0f / M_PI) + 90.0f;
        
        index++;
    }
    
    return true;
}
```

### 3. UNIFORM 배치 경계 확인 강화
```cpp
bool CComponentPlacementGenerator::PlaceUniform()
{
    int count = m_components.size();
    if (count == 0)
        return true;
    
    // 격자 계산
    int cols = static_cast<int>(std::ceil(std::sqrt(count)));
    int rows = static_cast<int>(std::ceil(static_cast<float>(count) / cols));
    
    float marginX = m_pcbWidth * 0.1f;   // X축 마진
    float marginY = m_pcbHeight * 0.1f;  // Y축 마진
    
    // Division by zero 방지
    float stepX = (cols > 1) ? 
        (m_pcbWidth - 2 * marginX) / (cols - 1) : 0.0f;
    float stepY = (rows > 1) ? 
  (m_pcbHeight - 2 * marginY) / (rows - 1) : 0.0f;
    
    int index = 0;
    for (auto& comp : m_components)
    {
     int row = index / cols;
        int col = index % cols;
        
        // X축 (수평) 배치
   if (cols > 1)
            comp.x = marginX + col * stepX;
   else
        comp.x = m_pcbWidth / 2.0f;  // 중앙
        
  // Y축 (수직) 배치
      if (rows > 1)
            comp.y = marginY + row * stepY;
        else
            comp.y = m_pcbHeight / 2.0f;  // 중앙
        
      comp.rotation = 0.0f;
    
        index++;
    }
    
    return true;
}
```

---

## ?? 좌표계 검증

### 테스트 케이스

#### PCB: 100mm x 80mm

```
┌──────────────────────────────────┐ (100, 80)
│         │
│      (50, 40)    │  ← 중심
│    *   │
│        │
└──────────────────────────────────┘
(0, 0)      (100, 0)

좌표 검증:
- X 범위: 0 ~ 100mm (수평, width)
- Y 범위: 0 ~ 80mm (수직, height)
- 중심: (50, 40)
```

#### GRID (2x2)
```
(10,30)  (60,30)
   *        *

(10,10)  (60,10)
   *     *

X: offsetX + col * spacing
Y: offsetY + row * spacing
```

#### THERMAL
```
   passive(50,55)
         *
passive  * IC(50,40) * passive
  *          *
      passive(50,25)
      *

중심: (50, 40)
반지름: 15mm
```

#### SIGNAL_FLOW
```
J1 → C1 → U1 → R1,R2
↓  ↓    ↓    ↓
X:10 X:30 X:50 X:70

좌→우 신호 흐름
```

---

## ? 수정 체크리스트

### 좌표 일관성
- [x] X축 = 수평 (width)
- [x] Y축 = 수직 (height)
- [x] 원점 = 좌하단 (0,0)
- [x] centerX = width / 2
- [x] centerY = height / 2

### 경계 검사
- [x] X: 0 ~ m_pcbWidth
- [x] Y: 0 ~ m_pcbHeight
- [x] 마진 고려
- [x] Division by zero 방지

### 알고리즘별 확인
- [x] MANUAL: 정상
- [x] GRID: 정상
- [x] THERMAL: 정상
- [??] FUNCTIONAL: 수정 필요
- [x] SIGNAL_FLOW: 정상
- [??] CIRCULAR: 개선 권장
- [??] UNIFORM: 강화 필요

---

## ?? 추천 수정 우선순위

### Priority 1 (필수)
1. **FUNCTIONAL 배치**: Y 좌표 오버플로우 수정
2. **UNIFORM 배치**: Division by zero 방지

### Priority 2 (권장)
3. **CIRCULAR 배치**: 반지름 계산 개선
4. **모든 배치**: 경계 검사 강화

### Priority 3 (선택)
5. **IsPositionValid() 활용**: 배치 후 검증
6. **GetStatistics()**: 경계 초과 경고

---

## ?? 올바른 좌표 사용법

### DO (권장)
```cpp
? X = 수평 위치 (left → right)
? Y = 수직 위치 (bottom → top)
? width = X축 크기
? height = Y축 크기
? centerX = width / 2
? centerY = height / 2
? 경계 검사 항상 수행
? 마진 고려
```

### DON'T (금지)
```cpp
? X와 Y 혼용
? width를 Y축으로 사용
? height를 X축으로 사용
? 경계 검사 누락
? 하드코딩된 좌표
? Division by zero
```

---

## ?? 테스트 시나리오

### 1. 경계 테스트
```cpp
// 모든 컴포넌트가 PCB 내부에 있는지 확인
for (const auto& comp : placements)
{
    ASSERT(comp.x >= 0 && comp.x <= pcbWidth);
  ASSERT(comp.y >= 0 && comp.y <= pcbHeight);
}
```

### 2. 중심 테스트
```cpp
// 중심 좌표 확인
float centerX = pcbWidth / 2;   // 50.0
float centerY = pcbHeight / 2;  // 40.0
ASSERT(abs(centerX - 50.0f) < 0.01f);
ASSERT(abs(centerY - 40.0f) < 0.01f);
```

### 3. 분산 테스트
```cpp
// UNIFORM: 컴포넌트가 골고루 분산되어 있는지
float avgX = sum(comp.x) / count;
float avgY = sum(comp.y) / count;
ASSERT(abs(avgX - centerX) < pcbWidth * 0.1f);
ASSERT(abs(avgY - centerY) < pcbHeight * 0.1f);
```

---

## ?? 요약

### 현재 상태
- ? 대부분의 알고리즘: X/Y 올바르게 사용
- ?? FUNCTIONAL: Y 좌표 오버플로우 위험
- ?? CIRCULAR: 반지름 계산 개선 필요
- ?? UNIFORM: 경계 조건 강화 필요

### 핵심 원칙
```
X축 = 수평 = width = 좌→우 = 100mm
Y축 = 수직 = height = 하→상 = 80mm
원점 = (0, 0) = 좌하단
```

### 다음 단계
1. FUNCTIONAL 배치 수정 적용
2. CIRCULAR 반지름 개선
3. UNIFORM 경계 검사 강화
4. 모든 배치에서 IsPositionValid() 호출
