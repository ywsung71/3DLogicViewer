# 레이어 선택 기능 사용 가이드

## ?? 새로운 기능: 레이어별 표시/숨김

ODB++ 레이어를 선택적으로 볼 수 있는 기능이 추가되었습니다!

## ?? 리소스 설정

### Visual Studio 리소스 에디터에서 추가할 컨트롤:

1. **레이어 리스트 컨트롤**
   - 컨트롤 타입: `List Control`
   - ID: `IDC_LIST_LAYERS` (1002)
   - 스타일:
     - View: Report
 - Align: Left

2. **모두 표시 버튼**
   - 컨트롤 타입: `Button`
   - ID: `IDC_BUTTON_SHOW_ALL` (1003)
   - Caption: `모두 표시`

3. **모두 숨김 버튼**
 - 컨트롤 타입: `Button`
   - ID: `IDC_BUTTON_HIDE_ALL` (1004)
   - Caption: `모두 숨김`

### 레이아웃 예시:
```
┌─────────────────────────────────────────────┐
│  3D Logic Viewer      │
├─────────────────────────────────────────────┤
│      │
│   ┌──────────────────┐  ┌───────────────┐  │
│   │         │  │ 레이어 목록   │  │
│   │   OpenGL View    │  ├───────────────┤  │
│   │   (Picture       │  │ ? top │  │
│   │    Control)      │  │ ? bottom      │  │
│   │                  │  │ ? gnd         │  │
│   │      │  │ ? power       │  │
│   └──────────────────┘  └───────────────┘  │
│    [모두 표시]        │
│[Load ODB++]           [모두 숨김]        │
└─────────────────────────────────────────────┘
```

## ?? 주요 기능

### 1. 레이어별 색상 구분
각 레이어는 고유한 색상으로 표시됩니다:
- **Top**: 초록색
- **Bottom**: 파란색
- **Power**: 빨간색
- **GND**: 노란색
- **Signal**: 자주색
- **기타**: 청록색

### 2. 체크박스로 표시/숨김
- ? 체크: 레이어 표시
- ? 언체크: 레이어 숨김
- 실시간 업데이트 (30 FPS)

### 3. 일괄 제어
- **모두 표시**: 모든 레이어 체크
- **모두 숨김**: 모든 레이어 언체크

## ?? 사용 방법

### 기본 사용
1. **ODB++ 로드**
   ```
   "Load ODB++" 버튼 클릭 → 디렉토리 선택
   ```

2. **레이어 목록 확인**
   ```
   우측 List Control에 레이어 목록 표시
   각 레이어는 기본적으로 체크됨 (표시 상태)
   ```

3. **개별 레이어 제어**
   ```
   레이어 체크박스 클릭 → 즉시 3D 뷰에 반영
   ```

4. **일괄 제어**
   ```
   "모두 표시" → 모든 레이어 ON
   "모두 숨김" → 모든 레이어 OFF
   ```

### 고급 사용

#### 특정 레이어만 보기
```
1. "모두 숨김" 클릭
2. 원하는 레이어만 체크
3. 3D 뷰에 선택한 레이어만 표시됨
```

#### 레이어 비교
```
1. Top 레이어만 표시
2. Bottom 레이어만 표시
3. 둘 다 표시하여 비교
```

#### PCB 단면 확인
```
1. 상단 레이어들 숨김
2. 하단 레이어들만 표시
3. 회전하여 다양한 각도에서 확인
```

## ?? 활용 예시

### 시나리오 1: 신호 레이어만 확인
```
? Top (Signal)     ? 선택
? Bottom (Signal)  ? 선택
? GND    ? 숨김
? Power? 숨김
```

### 시나리오 2: 전원 플레인 확인
```
? Top  ? 숨김
? Bottom? 숨김
? GND      ? 선택
? Power       ? 선택
```

### 시나리오 3: 외부 레이어만
```
? Top   ? 선택
? Bottom           ? 선택
? Inner1  ? 숨김
? Inner2           ? 숨김
```

## ?? 색상 커스터마이징 (향후 확장)

현재 구현된 색상 팔레트:
```cpp
초록: {0.0f, 0.7f, 0.0f}  // Top
파랑: {0.0f, 0.0f, 0.7f}  // Bottom
빨강: {0.7f, 0.0f, 0.0f}  // Power
노랑: {0.7f, 0.7f, 0.0f}  // GND
자주: {0.7f, 0.0f, 0.7f}  // Signal
청록: {0.0f, 0.7f, 0.7f}  // Etc
```

## ?? 레이어 정보 표시

List Control 컬럼:
1. **레이어**: 레이어 이름
2. **타입**: 레이어 타입 (Signal, Power, GND 등)
3. **정점**: 정점 개수 (추후 구현)

## ?? 코드 구조

### 핵심 클래스 및 메서드

#### COpenGLControl
```cpp
// 레이어별 데이터 설정
void SetODBLayers(const std::vector<LayerData>& layers);

// 레이어 표시/숨김
void SetLayerVisible(int layerIndex, bool visible);
bool IsLayerVisible(int layerIndex) const;

// 레이어 정보
int GetLayerCount() const;
std::string GetLayerName(int layerIndex) const;
```

#### CMy3DLogicViewerDlg
```cpp
// 초기화
void InitializeLayerList();
void UpdateLayerList();

// 이벤트 핸들러
void OnLvnItemchangedListLayers(NMHDR* pNMHDR, LRESULT* pResult);
void OnBnClickedButtonShowAll();
void OnBnClickedButtonHideAll();
```

#### LayerData 구조체
```cpp
struct LayerData
{
    std::string name;       // 레이어 이름
    std::vector<float> vertices;   // 정점 데이터
    std::vector<unsigned int> indices; // 인덱스 데이터
    bool visible; // 표시 여부
    float color[3];                // RGB 색상
};
```

## ?? 문제 해결

### List Control이 표시되지 않음
**원인**: 리소스 파일에 컨트롤 추가 안 됨
**해결**:
```
1. Resource View 열기
2. IDD_MY3DLOGICVIEWER_DIALOG 편집
3. List Control 추가 (ID: IDC_LIST_LAYERS)
```

### 체크박스가 작동하지 않음
**원인**: Extended Style 설정 누락
**해결**: 자동으로 설정됨 (LVS_EX_CHECKBOXES)

### 레이어 색상이 모두 같음
**원인**: 색상 팔레트 로직 확인 필요
**해결**: UpdateLayerColors() 구현 확인

### 체크해도 3D 뷰 변화 없음
**원인**: 이벤트 핸들러 연결 안 됨
**해결**: MESSAGE_MAP 확인
```cpp
ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_LAYERS, 
    &CMy3DLogicViewerDlg::OnLvnItemchangedListLayers)
```

## ?? 성능 최적화

### 렌더링 최적화
- 숨겨진 레이어는 렌더링하지 않음
- 체크 변경 시 즉시 반영 (30 FPS)
- 메모리 효율적 관리

### 대용량 데이터 처리
- 레이어별 독립적 버퍼 관리
- 필요한 레이어만 GPU에 전송
- VBO 사용 고려 (향후)

## ?? 추가 학습

### 레이어 구조 이해
```
ODB++ Step
├── Top (Component)
├── L2 (Signal)
├── L3 (GND)
├── L4 (Power)
├── L5 (Signal)
└── Bottom (Solder)
```

### OpenGL 렌더링 흐름
```
1. LoadAndDisplayODB()
   ↓
2. SetODBLayers()
   ↓
3. UpdateLayerList()
   ↓
4. Render() [30fps]
   ├── DrawGrid()
   └── DrawLayer() (visible 레이어만)
```

## ? 향후 개선 사항

### Phase 1: 기본 기능 ?
- [x] 레이어별 렌더링
- [x] 체크박스 제어
- [x] 색상 구분
- [x] 일괄 제어

### Phase 2: 고급 기능 (계획)
- [ ] 레이어 순서 변경
- [ ] 투명도 조절
- [ ] 색상 커스터마이징
- [ ] 레이어 그룹화

### Phase 3: UI 개선 (계획)
- [ ] 컨텍스트 메뉴
- [ ] 레이어 검색/필터
- [ ] 즐겨찾기 레이어
- [ ] 프리셋 저장/로드

### Phase 4: 분석 기능 (계획)
- [ ] 레이어 통계
- [ ] 면적 계산
- [ ] 구리 두께 표시
- [ ] DRC 체크

---

## ?? 완료!

레이어 선택 기능이 완전히 구현되었습니다.

**빌드 성공** ?
- OpenGLControl: 레이어별 렌더링 구현
- 3DLogicViewerDlg: UI 및 이벤트 처리
- Resource.h: 컨트롤 ID 정의

**다음 단계**:
1. Visual Studio 리소스 에디터에서 List Control 추가
2. 버튼 2개 추가 (모두 표시/숨김)
3. 프로그램 실행 및 테스트

즐거운 개발 되세요! ??
