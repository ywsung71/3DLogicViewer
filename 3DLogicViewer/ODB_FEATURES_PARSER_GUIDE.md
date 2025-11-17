# ODB++ Features 파서 - 구현 완료

## ?? 구현 내용

### 1. 새로 추가된 파일들

#### Features 파서
- **ODBFeaturesParser.h/cpp**: Features 파일 파싱 및 3D 지오메트리 생성
  - LINE, PAD, ARC, SURFACE, TEXT 모든 feature 타입 지원
  - Symbol/Aperture 크기 파싱
  - 3D 메시 자동 생성
  - 레이어별 높이 지원

### 2. Feature 타입

#### LINE (선)
```
형식: L [x1] [y1] [x2] [y2] [symbol] [polarity] [attributes]
예: L 10.0 10.0 20.0 10.0 r10 P
```
- 시작점과 끝점
- Symbol에서 선 두께 추출 (r10 = 0.01mm)
- 사각형 메시로 변환

#### PAD (패드)
```
형식: P [x] [y] [symbol] [polarity] [angle] [mirror] [attributes]
예: P 10.0 10.0 r50 P 0.0 N
```
- 위치, 회전, 미러링
- 원형(r) 또는 사각형(s) 패드
- 폴리곤 메시로 변환 (16 세그먼트)

#### ARC (아크)
```
형식: A [x_start] [y_start] [x_end] [y_end] [x_center] [y_center] [symbol] [polarity] [clockwise]
예: A 10.0 10.0 20.0 15.0 15.0 12.5 r10 P Y
```
- 시작점, 끝점, 중심점
- 시계방향/반시계방향
- 직선 세그먼트로 근사 (16 세그먼트)

#### SURFACE (폴리곤)
```
형식: S [polarity] [dcode] [attributes]
   OB [x] [y]  # Outline Begin
      OS [x] [y]  # Outline Segment
      OI [x] [y] [xc] [yc]  # Outline Island (Arc)
   OE  # Outline End
예:
S P 1 0
  OB 0 0
  OS 100 0
  OS 100 80
  OS 0 80
  OS 0 0
  OE
```
- 복잡한 폴리곤 형상
- 여러 island 지원 (홀 포함)
- Fan triangulation으로 메시 생성

#### TEXT (텍스트)
```
형식: T [x] [y] [font] [polarity] [mirror] [text_string] [attributes]
예: T 50.0 50.0 standard P N "U1"
```
- 위치, 폰트, 미러링
- 텍스트 내용

## ??? 데이터 구조

### ODBFeaturesData
```cpp
struct ODBFeaturesData {
    vector<ODBLine> lines;
    vector<ODBPad> pads;
    vector<ODBArc> arcs;
  vector<ODBSurface> surfaces;
    vector<ODBText> texts;
    
    // 렌더링용 통합 지오메트리
    vector<float> vertices;
    vector<unsigned int> indices;
};
```

### Feature 기본 구조
```cpp
struct ODBFeature {
    ODBFeatureType type;  // LINE, PAD, ARC, SURFACE, TEXT
    ODBPolarity polarity;  // POSITIVE, NEGATIVE
 string symbolName;     // Aperture 이름
    map<string,string> attributes;
};
```

## ?? Symbol/Aperture 형식

### 명명 규칙
```
r50  -> 원형, 50 mils 반지름
s100 -> 사각형, 100 mils 크기
```

### 단위 변환
- 1 mil = 0.001 inch = 0.0254 mm
- r50 = 50 mils = 1.27 mm 반지름

## ?? 3D 지오메트리 생성

### 레이어 높이 시스템
```cpp
layerIndex = 0, 1, 2, 3...
layerThickness = 0.2mm
layerHeight = layerIndex * layerThickness

Layer 0 (top):    z = 0.0mm
Layer 1 (gnd):    z = 0.2mm
Layer 2 (power):  z = 0.4mm
Layer 3 (bottom): z = 0.6mm
```

### LINE → 메시 변환
1. 선의 방향 벡터 계산
2. 수직 벡터로 두께 적용
3. 4개 정점 생성
4. 2개 삼각형으로 메시 생성

### PAD → 메시 변환
1. Symbol에서 형태와 크기 파싱
2. 원형: 16 세그먼트 원 생성
3. 사각형: 4개 정점 사각형 생성
4. Fan triangulation

### ARC → 메시 변환
1. 반지름과 각도 계산
2. 16개 직선 세그먼트로 근사
3. 각 세그먼트를 LINE으로 렌더링

### SURFACE → 메시 변환
1. OB/OS/OI 명령으로 폴리곤 구성
2. 각 island 처리
3. Fan triangulation

## ?? 사용 예제

### Features 파싱
```cpp
CODBFeaturesParser parser;
ODBFeaturesData featuresData;

if (parser.ParseFeatures(_T("C:\\path\\features"), featuresData))
{
    // 통계
  CString info;
    info.Format(_T("Lines: %d, Pads: %d, Arcs: %d, Surfaces: %d"),
      featuresData.lines.size(),
  featuresData.pads.size(),
  featuresData.arcs.size(),
     featuresData.surfaces.size());
}
```

### 3D 지오메트리 생성
```cpp
std::vector<float> vertices;
std::vector<unsigned int> indices;
float layerHeight = 0.0f;  // top layer

if (parser.GenerateGeometry(featuresData, 
    vertices, indices, layerHeight))
{
    // vertices: x,y,z 좌표
    // indices: 삼각형 인덱스
    // OpenGL로 렌더링
}
```

### ODBLoader 통합 사용
```cpp
CODBLoader loader;
loader.LoadODBDirectory(_T("C:\\path\\to\\odb"));

// Features 통계 확인
CString stats = loader.GetFeaturesStatistics();
// 각 레이어의 feature 수와 생성된 메시 정보 출력

// 3D 뷰에 표시
const auto& steps = loader.GetSteps();
for (const auto& step : steps)
{
    for (const auto& layer : step.layers)
    {
        // layer.vertices, layer.indices를 OpenGL에 전달
  // layer.featuresData로 상세 정보 접근
    }
}
```

## ?? 샘플 데이터 Features

### 생성된 샘플 (ODBSampleGenerator)
```
각 레이어마다:
- 3개 PAD (r50)
- 2개 LINE (r10)
```

## ?? 파싱 프로세스

### 1. 파일 읽기
```cpp
1. features 파일 열기
2. 라인별로 읽기
3. 주석(#) 제거
```

### 2. Feature 타입 판별
```cpp
첫 문자로 판별:
- L -> LINE
- P -> PAD
- A -> ARC
- S -> SURFACE (OB/OS/OI/OE까지 읽기)
- T -> TEXT
```

### 3. 지오메트리 생성
```cpp
각 feature → 3D 메시 변환
- 정점 배열 (vertices)
- 인덱스 배열 (indices)
- 레이어 높이 적용
```

## ?? 렌더링 최적화

### Fan Triangulation
```cpp
중심점 기준 부채꼴 삼각분할:
- N개 정점 → (N-2)개 삼각형
- GPU 친화적
```

### 메시 통합
```cpp
레이어별 모든 feature를 하나의 메시로:
- 단일 DrawCall
- 버텍스 버퍼 최적화
```

## ?? Features 통계 예시

```
Step: pcb
  Layer: top
Lines: 2
    Pads: 3
    Arcs: 0
    Surfaces: 0
    Texts: 0
    Vertices: 76
    Triangles: 38

  Layer: bottom
    Lines: 2
    Pads: 3
 Arcs: 0
    Surfaces: 0
  Texts: 0
    Vertices: 76
    Triangles: 38
```

## ?? 향후 개선 사항

### 1. Symbol 라이브러리
- [ ] symbols 디렉토리 파싱
- [ ] 복잡한 aperture 정의 지원
- [ ] 커스텀 심볼 로드

### 2. 고급 형상
- [ ] 정확한 아크 렌더링 (더 많은 세그먼트)
- [ ] B?zier 곡선 지원
- [ ] 복잡한 폴리곤 최적화

### 3. Polarity 처리
- [ ] NEGATIVE polarity 시각화
- [ ] Boolean 연산 (구리 추가/제거)

### 4. 성능 최적화
- [ ] LOD (Level of Detail)
- [ ] Frustum Culling
- [ ] 인스턴싱

### 5. 텍스트 렌더링
- [ ] 폰트 파일 로드
- [ ] 텍스트를 폴리곤으로 변환
- [ ] OpenGL 텍스트 렌더링

## ?? 알려진 제약사항

1. **Symbol 크기 파싱**: 간단한 형식만 지원 (r50, s100 등)
2. **Arc 근사**: 직선 세그먼트로 근사 (정확도 제한)
3. **Surface 홀**: 복잡한 홀 처리 미구현
4. **Text**: 실제 폰트 렌더링 미구현
5. **Polarity**: NEGATIVE 처리 미구현

## ?? 팁

### 정확도 vs 성능
```cpp
// 원형 패드 세그먼트 수
CreateCirclePolygon(x, y, r, 16, points);  // 기본
CreateCirclePolygon(x, y, r, 32, points);  // 고품질
CreateCirclePolygon(x, y, r, 8, points);   // 저품질/빠름
```

### 레이어 높이 조정
```cpp
// 각 레이어를 더 두껍게
float layerThickness = 0.5f;  // 기본 0.2mm

// 특정 레이어만 강조
if (layer.name == "top")
    layerThickness *= 2.0f;
```

### 메시 검증
```cpp
// 정점 수와 인덱스 수 확인
ASSERT(vertices.size() % 3 == 0);  // x,y,z 쌍
ASSERT(indices.size() % 3 == 0);   // 삼각형
```

## ? 테스트 체크리스트

- [x] LINE 파싱 및 렌더링
- [x] PAD 파싱 및 렌더링 (원형, 사각형)
- [x] ARC 파싱 및 렌더링
- [x] SURFACE 파싱 및 렌더링
- [x] 레이어 높이 시스템
- [x] Symbol 크기 파싱
- [x] ODBLoader 통합
- [ ] TEXT 렌더링
- [ ] Polarity 처리
- [ ] 복잡한 aperture

## ?? 디버깅 팁

### Feature 파싱 확인
```cpp
CString error = parser.GetLastError();
if (!error.IsEmpty())
{
    AfxMessageBox(error);  // 경고 메시지 확인
}
```

### 지오메트리 검증
```cpp
int lineCount = parser.GetLineCount();
int padCount = parser.GetPadCount();
// 예상 개수와 비교
```

### 렌더링 확인
```cpp
// 바운딩 박스 계산
float minX = FLT_MAX, maxX = -FLT_MAX;
for (size_t i = 0; i < vertices.size(); i += 3)
{
    minX = min(minX, vertices[i]);
    maxX = max(maxX, vertices[i]);
}
// 범위 확인
```

## ?? 참고 자료

- ODB++ 7.0 Features 명세
- OpenGL 메시 생성 기법
- Polygon Triangulation 알고리즘

---

**빌드 상태**: ? 성공 (경고 5개, 오류 0개)
