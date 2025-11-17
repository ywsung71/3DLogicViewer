#include "pch.h"
#include "ComponentPlacementGenerator.h"
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

CComponentPlacementGenerator::CComponentPlacementGenerator()
    : m_pcbWidth(100.0f)
    , m_pcbHeight(80.0f)
    , m_strategy(PlacementStrategy::UNIFORM)
{
    InitializePackageSizes();
    
    // 기본 그리드 설정
    m_gridSettings.spacing = 5.0f;
    m_gridSettings.offsetX = 10.0f;
    m_gridSettings.offsetY = 10.0f;
 m_gridSettings.columns = 10;
    m_gridSettings.rows = 8;
}

CComponentPlacementGenerator::~CComponentPlacementGenerator()
{
}

void CComponentPlacementGenerator::SetPCBSize(float width, float height)
{
    m_pcbWidth = width;
  m_pcbHeight = height;
}

void CComponentPlacementGenerator::SetStrategy(PlacementStrategy strategy)
{
    m_strategy = strategy;
}

void CComponentPlacementGenerator::SetGridSettings(const GridSettings& settings)
{
    m_gridSettings = settings;
}

void CComponentPlacementGenerator::AddPlacementZone(const PlacementZone& zone)
{
  m_zones.push_back(zone);
}

void CComponentPlacementGenerator::AddComponent(const std::string& refDes,
 const std::string& package,
         ComponentType type)
{
    ComponentPlacement comp;
  comp.refDes = refDes;
    comp.packageName = package;
    comp.type = type;
  comp.x = 0.0f;
    comp.y = 0.0f;
    comp.rotation = 0.0f;
    comp.isTopSide = true;
    
    m_components.push_back(comp);
}

bool CComponentPlacementGenerator::GeneratePlacement()
{
    switch (m_strategy)
    {
    case PlacementStrategy::MANUAL:
    return PlaceManual();
   
    case PlacementStrategy::GRID:
        return PlaceGrid();
    
    case PlacementStrategy::FUNCTIONAL:
    return PlaceFunctional();
    
  case PlacementStrategy::THERMAL:
        return PlaceThermal();
 
    case PlacementStrategy::SIGNAL_FLOW:
        return PlaceSignalFlow();
    
    case PlacementStrategy::CIRCULAR:
        return PlaceCircular();
    
    case PlacementStrategy::UNIFORM:
    default:
        return PlaceUniform();
    }
}

const std::vector<ComponentPlacement>& CComponentPlacementGenerator::GetPlacements() const
{
    return m_components;
}

bool CComponentPlacementGenerator::PlaceManual()
{
    // 수동 배치는 사용자가 직접 좌표를 설정해야 함
    return true;
}

bool CComponentPlacementGenerator::PlaceGrid()
{
  // 그리드 기반 배치
    int index = 0;
    
    for (auto& comp : m_components)
    {
  int row = index / m_gridSettings.columns;
        int col = index % m_gridSettings.columns;
        
        comp.x = m_gridSettings.offsetX + col * m_gridSettings.spacing;
  comp.y = m_gridSettings.offsetY + row * m_gridSettings.spacing;
        comp.rotation = 0.0f;
        
        index++;
    }
    
    return true;
}

bool CComponentPlacementGenerator::PlaceFunctional()
{
    // 기능별 그룹화 배치
    // 1. 컴포넌트 타입별로 분류
    std::map<ComponentType, std::vector<ComponentPlacement*>> typeGroups;
    
    for (auto& comp : m_components)
    {
   typeGroups[comp.type].push_back(&comp);
    }
    
    // 2. 각 타입별로 영역 할당
    float zoneWidth = m_pcbWidth / typeGroups.size();
    int zoneIndex = 0;
    
    for (auto& group : typeGroups)
    {
        float zoneX = zoneIndex * zoneWidth;
  int compIndex = 0;
        int compsInZone = static_cast<int>(group.second.size());
        
        // Y 간격 계산 (PCB 높이를 고려)
        float margin = 10.0f;
        float availableHeight = m_pcbHeight - 2 * margin;
float spacing = (compsInZone > 1) ? 
     availableHeight / (compsInZone - 1) : 0.0f;
        
        for (auto* comp : group.second)
        {
            comp->x = zoneX + zoneWidth / 2.0f;  // 영역 중앙 (X축)
   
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

bool CComponentPlacementGenerator::PlaceThermal()
{
    // 열 관리 기반 배치
    // IC는 중앙에, 수동소자는 주변에 배치
    
    float centerX = m_pcbWidth / 2.0f;
    float centerY = m_pcbHeight / 2.0f;
    
    std::vector<ComponentPlacement*> ics;
    std::vector<ComponentPlacement*> passives;
    std::vector<ComponentPlacement*> others;
    
    for (auto& comp : m_components)
    {
 if (comp.type == ComponentType::IC)
            ics.push_back(&comp);
        else if (comp.type == ComponentType::RESISTOR || 
    comp.type == ComponentType::CAPACITOR)
   passives.push_back(&comp);
        else
     others.push_back(&comp);
    }
    
    // IC를 중앙에 배치
    int icIndex = 0;
    for (auto* ic : ics)
    {
   ic->x = centerX + (icIndex - ics.size() / 2.0f) * 10.0f;
        ic->y = centerY;
     ic->rotation = 0.0f;
     icIndex++;
    }
    
    // 수동소자를 IC 주변에 원형으로 배치
    int passiveIndex = 0;
    float radius = 15.0f;
    
    for (auto* passive : passives)
    {
        float angle = 2.0f * M_PI * passiveIndex / passives.size();
  passive->x = centerX + radius * std::cos(angle);
        passive->y = centerY + radius * std::sin(angle);
      passive->rotation = angle * 180.0f / M_PI;
        passiveIndex++;
    }
    
    // 기타 컴포넌트는 가장자리에 배치
    int otherIndex = 0;
    for (auto* other : others)
    {
        float margin = 10.0f;
   if (otherIndex % 4 == 0)  // 좌측
   {
   other->x = margin;
       other->y = margin + (otherIndex / 4) * 10.0f;
        }
        else if (otherIndex % 4 == 1)  // 상단
        {
    other->x = margin + (otherIndex / 4) * 10.0f;
       other->y = m_pcbHeight - margin;
        }
  else if (otherIndex % 4 == 2)  // 우측
   {
          other->x = m_pcbWidth - margin;
       other->y = m_pcbHeight - margin - (otherIndex / 4) * 10.0f;
}
        else  // 하단
        {
   other->x = m_pcbWidth - margin - (otherIndex / 4) * 10.0f;
 other->y = margin;
        }
   other->rotation = 0.0f;
        otherIndex++;
    }
    
    return true;
}

bool CComponentPlacementGenerator::PlaceSignalFlow()
{
    // 신호 흐름 기반 배치 (좌→우)
    // 입력 커넥터 → 전원 → IC → 출력 커넥터
    
    float margin = 10.0f;
float currentX = margin;
    float stepX = (m_pcbWidth - 2 * margin) / 4.0f;
    
// 단계별 배치
    std::map<int, std::vector<ComponentPlacement*>> stages;
    
    for (auto& comp : m_components)
    {
        int stage = 2;// 기본 중앙
        
    if (comp.type == ComponentType::CONNECTOR)
       stage = (comp.refDes[0] == 'J' && comp.refDes[1] == '1') ? 0 : 4;
     else if (comp.type == ComponentType::CAPACITOR)
   stage = 1;
    else if (comp.type == ComponentType::IC)
          stage = 2;
        else if (comp.type == ComponentType::RESISTOR)
            stage = 3;
   
        stages[stage].push_back(&comp);
    }
    
    // 각 단계별로 수직 배치
    for (auto& stage : stages)
    {
        float x = margin + stage.first * stepX;
        int index = 0;
  
  for (auto* comp : stage.second)
  {
   float y = margin + index * 10.0f;
   if (y > m_pcbHeight - margin)
  y = m_pcbHeight / 2.0f + (index % 2) * 10.0f;
            
      comp->x = x;
         comp->y = y;
     comp->rotation = 0.0f;
 index++;
}
    }
    
    return true;
}

bool CComponentPlacementGenerator::PlaceCircular()
{
    // 원형 배치 (중앙 주위로)
    float centerX = m_pcbWidth / 2.0f;   // 50.0mm
    float centerY = m_pcbHeight / 2.0f;  // 40.0mm
 
    // 안전한 반지름 계산
 float marginX = 10.0f;
    float marginY = 10.0f;
    float maxRadiusX = (m_pcbWidth / 2.0f) - marginX;   // 40mm
    float maxRadiusY = (m_pcbHeight / 2.0f) - marginY;  // 30mm
    
    // 실제 사용할 반지름 (더 작은 값 사용)
    float radius = (std::min)(maxRadiusX, maxRadiusY);
    
 int index = 0;
    for (auto& comp : m_components)
    {
        float angle = 2.0f * M_PI * index / m_components.size();
        
        comp.x = centerX + radius * std::cos(angle);  // X축 (수평)
     comp.y = centerY + radius * std::sin(angle);  // Y축 (수직)
        comp.rotation = (angle * 180.0f / M_PI) + 90.0f;  // 중심을 향하도록
        
        index++;
    }
    
return true;
}

bool CComponentPlacementGenerator::PlaceUniform()
{
    // 균등 분산 배치
    int count = static_cast<int>(m_components.size());
    if (count == 0)
        return true;
    
    // 격자 계산
int cols = static_cast<int>(std::ceil(std::sqrt(static_cast<float>(count))));
    int rows = static_cast<int>(std::ceil(static_cast<float>(count) / cols));
    
    float marginX = m_pcbWidth * 0.1f;   // X축 마진 (10%)
    float marginY = m_pcbHeight * 0.1f;  // Y축 마진 (10%)
    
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

bool CComponentPlacementGenerator::OptimizePlacement()
{
    // 배치 최적화 (간단한 스왑 기반)
    // 총 배선 길이 최소화
    return true;
}

bool CComponentPlacementGenerator::CheckCollisions() const
{
    // 충돌 검사
    for (size_t i = 0; i < m_components.size(); i++)
    {
        const auto& comp1 = m_components[i];
   PackageSize size1 = GetPackageSize(comp1.packageName);
        
        for (size_t j = i + 1; j < m_components.size(); j++)
        {
   const auto& comp2 = m_components[j];
       PackageSize size2 = GetPackageSize(comp2.packageName);
            
            // 바운딩 박스 충돌 검사
        float dist = CalculateDistance(comp1.x, comp1.y, comp2.x, comp2.y);
 float minDist = (size1.length + size2.length) / 2.0f + 1.0f;  // 1mm 간격
      
            if (dist < minDist)
  return false;  // 충돌 발견
  }
    }
    
    return true;
}

CString CComponentPlacementGenerator::GetStatistics() const
{
    CString stats;
    
    stats.AppendFormat(_T("PCB Size: %.1f x %.1f mm\n"), m_pcbWidth, m_pcbHeight);
    stats.AppendFormat(_T("Total Components: %d\n"), m_components.size());
    stats += _T("\n");
    
    // 타입별 통계
    std::map<ComponentType, int> typeCounts;
    for (const auto& comp : m_components)
    {
      typeCounts[comp.type]++;
    }
    
    stats += _T("By Type:\n");
    for (const auto& pair : typeCounts)
    {
      const char* typeName = "Unknown";
   switch (pair.first)
        {
        case ComponentType::RESISTOR: typeName = "Resistors"; break;
     case ComponentType::CAPACITOR: typeName = "Capacitors"; break;
  case ComponentType::IC: typeName = "ICs"; break;
        case ComponentType::CONNECTOR: typeName = "Connectors"; break;
      case ComponentType::LED: typeName = "LEDs"; break;
 }
        stats.AppendFormat(_T("  %s: %d\n"), CString(typeName), pair.second);
    }
    
    // 밀집도 계산
    float pcbArea = m_pcbWidth * m_pcbHeight;
    float usedArea = 0.0f;
    
    for (const auto& comp : m_components)
  {
    PackageSize size = GetPackageSize(comp.packageName);
   usedArea += size.length * size.width;
    }
    
    float density = (usedArea / pcbArea) * 100.0f;
    stats.AppendFormat(_T("\nDensity: %.1f%%\n"), density);
    
    return stats;
}

PackageSize CComponentPlacementGenerator::GetPackageSize(const std::string& packageName) const
{
    auto it = m_packageSizes.find(packageName);
  if (it != m_packageSizes.end())
   return it->second;
    
    // 기본값
    PackageSize defaultSize;
    defaultSize.packageName = packageName;
    defaultSize.length = 2.0f;
    defaultSize.width = 2.0f;
    defaultSize.height = 1.0f;
    defaultSize.type = ComponentType::OTHER;
    return defaultSize;
}

ComponentType CComponentPlacementGenerator::GetComponentTypeFromRefDes(const std::string& refDes) const
{
    if (refDes.empty())
        return ComponentType::OTHER;
    
    char prefix = refDes[0];
    
    switch (prefix)
    {
    case 'R': return ComponentType::RESISTOR;
    case 'C': return ComponentType::CAPACITOR;
    case 'U': return ComponentType::IC;
    case 'J': case 'P': return ComponentType::CONNECTOR;
    case 'D': return ComponentType::LED;
    case 'L': return ComponentType::INDUCTOR;
    case 'Q': return ComponentType::TRANSISTOR;
    default: return ComponentType::OTHER;
    }
}

PlacementZone* CComponentPlacementGenerator::FindBestZone(ComponentType type)
{
    for (auto& zone : m_zones)
    {
     if (zone.allowedType == type || zone.allowedType == ComponentType::OTHER)
            return &zone;
    }
    return nullptr;
}

bool CComponentPlacementGenerator::IsPositionValid(float x, float y, const PackageSize& size) const
{
    float halfW = size.width / 2.0f;
    float halfL = size.length / 2.0f;
    
    // PCB 경계 확인
    if (x - halfW < 0 || x + halfW > m_pcbWidth)
        return false;
    if (y - halfL < 0 || y + halfL > m_pcbHeight)
   return false;
    
    return true;
}

float CComponentPlacementGenerator::CalculateDistance(float x1, float y1, float x2, float y2) const
{
    float dx = x2 - x1;
    float dy = y2 - y1;
 return std::sqrt(dx * dx + dy * dy);
}

void CComponentPlacementGenerator::InitializePackageSizes()
{
    // 표준 SMT 패키지
  PackageSize r0402 = { "R0402", 1.0f, 0.5f, 0.35f, ComponentType::RESISTOR };
    PackageSize r0603 = { "R0603", 1.6f, 0.8f, 0.45f, ComponentType::RESISTOR };
    PackageSize r0805 = { "R0805", 2.0f, 1.25f, 0.5f, ComponentType::RESISTOR };
    PackageSize r1206 = { "R1206", 3.2f, 1.6f, 0.55f, ComponentType::RESISTOR };
    
    PackageSize c0402 = { "C0402", 1.0f, 0.5f, 0.5f, ComponentType::CAPACITOR };
    PackageSize c0603 = { "C0603", 1.6f, 0.8f, 0.8f, ComponentType::CAPACITOR };
    PackageSize c0805 = { "C0805", 2.0f, 1.25f, 1.0f, ComponentType::CAPACITOR };
    
    // IC 패키지
    PackageSize qfn16 = { "QFN16", 4.0f, 4.0f, 0.9f, ComponentType::IC };
  PackageSize qfn32 = { "QFN32", 5.0f, 5.0f, 0.9f, ComponentType::IC };
    PackageSize soic8 = { "SOIC8", 4.9f, 3.9f, 1.5f, ComponentType::IC };
    
    // 커넥터
    PackageSize hdr1x4 = { "HDR1X4", 10.0f, 2.54f, 8.5f, ComponentType::CONNECTOR };
    
    m_packageSizes[r0402.packageName] = r0402;
  m_packageSizes[r0603.packageName] = r0603;
    m_packageSizes[r0805.packageName] = r0805;
    m_packageSizes[r1206.packageName] = r1206;
    
    m_packageSizes[c0402.packageName] = c0402;
    m_packageSizes[c0603.packageName] = c0603;
    m_packageSizes[c0805.packageName] = c0805;
    
    m_packageSizes[qfn16.packageName] = qfn16;
    m_packageSizes[qfn32.packageName] = qfn32;
    m_packageSizes[soic8.packageName] = soic8;
    
    m_packageSizes[hdr1x4.packageName] = hdr1x4;
}
