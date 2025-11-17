# 3D Logic Viewer - 설치 및 실행 가이드

## 빌드 성공! ??

프로젝트가 성공적으로 빌드되었습니다. 이제 아래 단계를 따라 실행하세요.

## 실행 전 필수 단계: Picture Control 설정

### 방법 1: Visual Studio 리소스 에디터 사용 (권장)

1. **Solution Explorer**에서 `My3DLogicViewer.rc` 더블클릭
2. **Dialog** 폴더 확장
3. `IDD_MY3DLOGICVIEWER_DIALOG` 더블클릭
4. **툴박스**에서 **Picture Control** 컨트롤을 대화상자에 드래그
5. Picture Control을 원하는 크기로 조정 (예: 600x400)
6. Picture Control을 **우클릭** → **Properties**
7. **ID** 속성을 `IDC_PICTURE_OPENGL`로 변경 (이미 1000으로 설정되어 있음)
8. **Ctrl+S**로 저장

### 방법 2: 이미 리소스에 Picture Control이 있는 경우

리소스 파일을 확인하여 `IDC_PICTURE_3D` (ID 1000)가 이미 있다면:
- 해당 컨트롤의 ID가 `1000`인지 확인
- `Resource.h`에서 `IDC_PICTURE_OPENGL`이 `1000`으로 정의되어 있는지 확인
- 이미 설정되어 있으므로 바로 실행 가능!

## 프로그램 실행

### 1. 빌드 및 실행
```
F5 키 또는 Debug → Start Debugging
```

### 2. ODB++ 프로젝트 로드
1. **"Load ODB++"** 버튼 클릭
2. ODB++ 프로젝트 디렉토리 선택
3. 3D 뷰에 PCB가 표시됨

### 3. 3D 뷰 조작
- **마우스 좌클릭 + 드래그**: 3D 모델 회전
- **마우스 휠**: 줌 인/아웃
- 실시간 30 FPS로 렌더링됨

## ODB++ 테스트 데이터

### ODB++ 디렉토리 구조 예제
```
TestODB/
├── matrix/
│   └── matrix  (레이어 정보)
└── steps/
    └── pcb/
        ├── profile      (보드 외곽선)
  ├── stephdr      (스텝 헤더)
        └── layers/
   ├── top
  ├── bottom
            ├── gnd
      └── power
```

### 샘플 데이터가 없는 경우
프로그램은 ODB++ 디렉토리 구조만 확인하고 **간단한 PCB 보드 형태**를 생성합니다:
- 20mm x 15mm 크기의 초록색 보드
- 양면 구조 (상단/하단)
- 와이어프레임 오버레이

## 구현된 주요 클래스

### COpenGLControl
- OpenGL 컨텍스트 관리
- 3D 렌더링 엔진
- 카메라 제어 (회전, 줌)
- 그리드 및 지오메트리 렌더링

### CODBLoader
- ODB++ 디렉토리 파싱
- Steps 및 Layers 읽기
- 지오메트리 데이터 생성
- 에러 처리 및 메시지

### CMy3DLogicViewerDlg
- 메인 UI 관리
- OpenGL 초기화
- 마우스 인터랙션 처리
- 파일 다이얼로그 관리

## 문제 해결

### "Picture Control을 찾을 수 없습니다" 메시지
→ 위의 "Picture Control 설정" 단계를 수행하세요

### OpenGL 초기화 실패
→ 그래픽 드라이버를 최신 버전으로 업데이트하세요

### ODB++ 로드 실패
→ 선택한 디렉토리에 `matrix` 및 `steps` 폴더가 있는지 확인하세요

### 빌드 오류
→ 프로젝트가 이미 성공적으로 빌드되었습니다!
→ Clean Solution 후 Rebuild를 시도하세요

## 향후 개선 사항

### Phase 1: ODB++ 파싱 완성
- [ ] Features 파일 완전 파싱 (LINE, PAD, ARC, SURFACE)
- [ ] Symbols 정의 처리
- [ ] Attributes 읽기
- [ ] 실제 좌표계 변환

### Phase 2: 렌더링 향상
- [ ] 레이어별 색상 구분
- [ ] 레이어 ON/OFF 토글
- [ ] Top/Bottom/Side 뷰 프리셋
- [ ] Anti-aliasing
- [ ] 텍스처 매핑

### Phase 3: UI/UX
- [ ] 레이어 리스트 뷰 추가
- [ ] 툴바 추가 (Zoom Fit, Reset View)
- [ ] 상태 표시줄 (정점 수, FPS)
- [ ] 측정 도구
- [ ] 스냅샷 저장 기능

### Phase 4: 성능 최적화
- [ ] VBO (Vertex Buffer Object) 사용
- [ ] Frustum Culling
- [ ] LOD (Level of Detail)
- [ ] 멀티스레드 로딩

## 기술 정보

- **프레임워크**: MFC (Microsoft Foundation Classes)
- **그래픽 API**: OpenGL 1.x (Fixed Pipeline)
- **C++ 표준**: C++14
- **빌드 도구**: Visual Studio 2019/2022
- **플랫폼**: Windows x86/x64

## 라이선스

이 프로젝트는 교육 및 샘플 목적으로 제공됩니다.

---
**작성일**: 2024
**버전**: 1.0.0
