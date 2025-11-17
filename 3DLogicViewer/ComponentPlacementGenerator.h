#pragma once

#include <vector>
#include <string>
#include <map>

// 컴포넌트 배치 전략
enum class PlacementStrategy
{
    MANUAL,          // 수동 배치
    GRID,   // 그리드 배치
    FUNCTIONAL,   // 기능별 그룹화
    THERMAL,         // 열 관리 기반
    SIGNAL_FLOW,     // 신호 흐름 기반
    CIRCULAR,   // 원형 배치
    UNIFORM  // 균등 분산
};

// 컴포넌트 타입
enum class ComponentType
{
  RESISTOR,
    CAPACITOR,
    IC,
    CONNECTOR,
    LED,
    CRYSTAL,
    INDUCTOR,
    DIODE,
    TRANSISTOR,
    OTHER
};

// 컴포넌트 크기 정의 (패키지별)
struct PackageSize
{
    std::string packageName;
    float length;    // mm
    float width;   // mm
    float height;    // mm
    ComponentType type;
};

// 배치 영역 정의
struct PlacementZone
{
    std::string name;
    float x; // 영역 시작 X
    float y;        // 영역 시작 Y
    float width;    // 영역 너비
    float height;   // 영역 높이
    ComponentType allowedType;  // 허용 컴포넌트 타입
};

// 그리드 설정
struct GridSettings
{
    float spacing;      // 그리드 간격 (mm)
    float offsetX;   // X 오프셋
    float offsetY;      // Y 오프셋
    int columns;        // 열 수
    int rows;     // 행 수
};

// 컴포넌트 배치 정보
struct ComponentPlacement
{
    std::string refDes;     // 참조 지정자 (R1, U1, etc)
    std::string packageName;
    ComponentType type;
    float x;
    float y;
    float rotation;
    bool isTopSide;
    std::string zone;  // 배치 영역
};

// 컴포넌트 배치 생성기
class CComponentPlacementGenerator
{
public:
    CComponentPlacementGenerator();
    ~CComponentPlacementGenerator();
    
    // PCB 크기 설정
    void SetPCBSize(float width, float height);
    
    // 배치 전략 설정
    void SetStrategy(PlacementStrategy strategy);
    
    // 그리드 설정
    void SetGridSettings(const GridSettings& settings);
  
    // 배치 영역 추가
    void AddPlacementZone(const PlacementZone& zone);
    
    // 컴포넌트 추가
    void AddComponent(const std::string& refDes,
   const std::string& package,
   ComponentType type);
    
// 자동 배치 생성
    bool GeneratePlacement();
    
    // 배치 결과 가져오기
    const std::vector<ComponentPlacement>& GetPlacements() const;
    
    // 배치 통계
    CString GetStatistics() const;
    
    // 배치 최적화
    bool OptimizePlacement();
    
    // 충돌 검사
    bool CheckCollisions() const;
    
private:
    float m_pcbWidth;
    float m_pcbHeight;
    PlacementStrategy m_strategy;
    GridSettings m_gridSettings;
    
    std::vector<PlacementZone> m_zones;
    std::vector<ComponentPlacement> m_components;
    std::map<std::string, PackageSize> m_packageSizes;
    
    // 배치 알고리즘
    bool PlaceManual();
    bool PlaceGrid();
    bool PlaceFunctional();
    bool PlaceThermal();
  bool PlaceSignalFlow();
    bool PlaceCircular();
    bool PlaceUniform();
    
    // 유틸리티
    PackageSize GetPackageSize(const std::string& packageName) const;
    ComponentType GetComponentTypeFromRefDes(const std::string& refDes) const;
    PlacementZone* FindBestZone(ComponentType type);
    bool IsPositionValid(float x, float y, const PackageSize& size) const;
    float CalculateDistance(float x1, float y1, float x2, float y2) const;
    
    // 표준 패키지 크기 초기화
    void InitializePackageSizes();
};
