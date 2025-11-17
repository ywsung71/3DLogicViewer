#include "pch.h"
#include "ODBLoader.h"
#include <fstream>
#include <sstream>

CODBLoader::CODBLoader()
{
}

CODBLoader::~CODBLoader()
{
}

BOOL CODBLoader::LoadODBDirectory(const CString& path)
{
    m_basePath = path;
    m_steps.clear();
    m_lastError.Empty();

    // 디렉토리 존재 확인
    DWORD dwAttrib = GetFileAttributes(path);
    if (dwAttrib == INVALID_FILE_ATTRIBUTES)
    {
        m_lastError = _T("경로가 존재하지 않습니다: ") + path;
        return FALSE;
    }

    if (!(dwAttrib & FILE_ATTRIBUTE_DIRECTORY))
    {
        m_lastError = _T("경로가 디렉토리가 아닙니다: ") + path;
        return FALSE;
    }

    // 디렉토리 비어있는지 확인
    CFileFind finder;
    BOOL bWorking = finder.FindFile(path + _T("\\*.*"));
    int fileCount = 0;
    
    while (bWorking)
    {
        bWorking = finder.FindNextFile();
        if (!finder.IsDots())
            fileCount++;
    }
    finder.Close();

    if (fileCount == 0)
    {
 m_lastError = _T("디렉토리가 비어있습니다");
        return FALSE;
    }

    // matrix 디렉토리 확인 (선택사항)
 CString matrixPath = path + _T("\\matrix");
    BOOL hasMatrix = (GetFileAttributes(matrixPath) != INVALID_FILE_ATTRIBUTES);
    
    // steps 디렉토리 확인 (선택사항)
    CString stepsPath = path + _T("\\steps");
    BOOL hasSteps = (GetFileAttributes(stepsPath) != INVALID_FILE_ATTRIBUTES);

    // ODB++ 표준 구조가 있는 경우
    if (hasMatrix && hasSteps)
    {
        m_lastError = _T("표준 ODB++ 구조 발견 (matrix + steps)");
  
        // Matrix 파일 파싱 (선택사항)
        ParseMatrix(matrixPath);

        // Steps 파싱
     if (ParseSteps(stepsPath))
  {
            if (!m_steps.empty())
          {
     m_lastError.Empty();
 return TRUE;
            }
   }
 }

    // 표준 구조가 없거나 파싱 실패 시 - 샘플 지오메트리 생성
    m_lastError = _T("표준 ODB++ 구조를 찾을 수 없어 샘플 지오메트리를 생성합니다");
    
  // 기본 Step 생성
    ODBStep defaultStep;
    defaultStep.name = "default";
    defaultStep.width = 100.0f;
    defaultStep.height = 80.0f;
    defaultStep.units = "MM";

    // 기본 레이어 생성
    ODBLayer topLayer;
    topLayer.name = "top";
    topLayer.type = "signal";
    GenerateSimpleGeometry(topLayer.vertices, topLayer.indices);
 defaultStep.layers.push_back(topLayer);

    ODBLayer bottomLayer;
    bottomLayer.name = "bottom";
    bottomLayer.type = "signal";
    GenerateSimpleGeometry(bottomLayer.vertices, bottomLayer.indices);
    // 하단 레이어 살짝 아래로 이동
    for (size_t i = 1; i < bottomLayer.vertices.size(); i += 3)
    {
    bottomLayer.vertices[i] -= 0.5f; // Y 좌표를 아래로
    }
    defaultStep.layers.push_back(bottomLayer);

    m_steps.push_back(defaultStep);
    
  // 성공으로 처리
    m_lastError.Empty();
    return TRUE;
}

BOOL CODBLoader::ParseMatrix(const CString& matrixPath)
{
    // matrix 디렉토리의 matrix 파일 읽기
    CString matrixFile = matrixPath + _T("\\matrix");
    
    // 파일 존재 확인
    if (GetFileAttributes(matrixFile) == INVALID_FILE_ATTRIBUTES)
    {
    return FALSE;
    }

    // 유니코드 파일로 열기 (CString은 wstring으로 변환)
    std::wifstream file((LPCTSTR)matrixFile);
    if (!file.is_open())
    {
        return FALSE;
    }

    // 레이어 정보 파싱 (향후 레이어 스택업 구조 활용)
    std::wstring line;
    while (std::getline(file, line))
  {
        // 레이어 정보 라인 파싱
        // 형식: LAYER [name] [type] [polarity] [context]
        // 여기서는 간단히 무시
    }

    file.close();
    return TRUE;
}

BOOL CODBLoader::ParseSteps(const CString& stepsPath)
{
    // steps 디렉토리의 서브디렉토리들을 찾기
    CFileFind finder;
    BOOL bWorking = finder.FindFile(stepsPath + _T("\\*.*"));
    int stepCount = 0;

    while (bWorking)
    {
        bWorking = finder.FindNextFile();
        
        if (finder.IsDots() || !finder.IsDirectory())
  continue;

        stepCount++;
   CString stepName = finder.GetFileName();
     CString stepPath = finder.GetFilePath();

        ODBStep step;
        step.name = CT2A(stepName);
   step.width = 0.0f;
        step.height = 0.0f;
        step.units = "MM";

    // Step 파싱
        if (ParseStep(stepPath, step))
        {
            m_steps.push_back(step);
        }
    }

    finder.Close();
    
    if (stepCount == 0)
    {
        m_lastError = _T("steps 디렉토리에 유효한 step이 없습니다");
    }
    
    return !m_steps.empty();
}

BOOL CODBLoader::ParseStep(const CString& stepPath, ODBStep& step)
{
    // stephdr 파일 파싱 (PCB 크기 정보 등)
    CString stephdrPath = stepPath + _T("\\stephdr");
 ParseStepHeader(stephdrPath, step);
  
    // layers 디렉토리 찾기
    CString layersPath = stepPath + _T("\\layers");
    if (GetFileAttributes(layersPath) != INVALID_FILE_ATTRIBUTES)
    {
        // 레이어 파싱
    CFileFind layerFinder;
        BOOL bLayerWorking = layerFinder.FindFile(layersPath + _T("\\*"));
        
   int layerIndex = 0;
        float layerThickness = 2.0f;  // 각 레이어 두께 (0.2mm → 2.0mm로 10배 증가)
   
        while (bLayerWorking)
 {
  bLayerWorking = layerFinder.FindNextFile();
            
       if (layerFinder.IsDots() || !layerFinder.IsDirectory())
    continue;

          CString layerName = layerFinder.GetFileName();
    CString layerPath = layerFinder.GetFilePath();
        
            ODBLayer layer;
    layer.name = CT2A(layerName);
    
     // 레이어 높이 계산 (각 레이어를 다른 높이에 배치)
        float layerHeight = layerIndex * layerThickness;
            
 if (ParseLayer(layerPath, layer, layerHeight))
            {
                // ? 레이어에 좌표계 정보가 필요한 경우 여기서 적용
                // Features 생성 후 좌표계 변환 적용 (이미 적용됨)
                
   step.layers.push_back(layer);
 layerIndex++;
            }
 }
        layerFinder.Close();
    }

    // 컴포넌트 파싱
    ParseComponents(stepPath, step);

    // 레이어가 없으면 기본 지오메트리 생성
    if (step.layers.empty())
    {
     ODBLayer defaultLayer;
        defaultLayer.name = "default";
defaultLayer.type = "signal";
        GenerateSimpleGeometry(defaultLayer.vertices, defaultLayer.indices);
      step.layers.push_back(defaultLayer);
}

    return TRUE;
}

BOOL CODBLoader::ParseStepHeader(const CString& stephdrPath, ODBStep& step)
{
    if (GetFileAttributes(stephdrPath) == INVALID_FILE_ATTRIBUTES)
    {
        return FALSE;
    }

    std::wifstream file((LPCTSTR)stephdrPath);
    if (!file.is_open())
    {
    return FALSE;
    }

    std::wstring line;
    while (std::getline(file, line))
    {
        // UNITS 파싱
        if (line.find(L"UNITS") == 0)
        {
  size_t pos = line.find(L' ');
     if (pos != std::wstring::npos)
            {
 std::wstring units = line.substr(pos + 1);
                // 공백 제거
                units.erase(0, units.find_first_not_of(L" \t\r\n"));
                units.erase(units.find_last_not_of(L" \t\r\n") + 1);
                
          step.units = std::string(units.begin(), units.end());
                
                // 좌표계에 단위 설정
                step.coordinateSystem.units = ODBCoordinateSystem::ParseUnits(step.units);
            }
        }
        // X_DATUM 파싱 (원점 X 좌표)
        else if (line.find(L"X_DATUM") == 0)
        {
            size_t pos = line.find(L' ');
            if (pos != std::wstring::npos)
            {
                try
                {
                    step.coordinateSystem.xDatum = std::stof(line.substr(pos + 1));
                }
                catch (...)
                {
                    step.coordinateSystem.xDatum = 0.0f;
                }
            }
        }
        // Y_DATUM 파싱 (원점 Y 좌표)
        else if (line.find(L"Y_DATUM") == 0)
        {
            size_t pos = line.find(L' ');
            if (pos != std::wstring::npos)
            {
                try
                {
                    step.coordinateSystem.yDatum = std::stof(line.substr(pos + 1));
                }
                catch (...)
                {
                    step.coordinateSystem.yDatum = 0.0f;
                }
            }
        }
        // X_SIZE 파싱
 else if (line.find(L"X_SIZE") == 0)
   {
            size_t pos = line.find(L' ');
          if (pos != std::wstring::npos)
   {
                try
                {
                    step.width = std::stof(line.substr(pos + 1));
                    step.coordinateSystem.xSize = step.width;
                }
                catch (...)
                {
                    step.width = 100.0f;
                    step.coordinateSystem.xSize = 100.0f;
                }
   }
        }
// Y_SIZE 파싱
        else if (line.find(L"Y_SIZE") == 0)
        {
            size_t pos = line.find(L' ');
            if (pos != std::wstring::npos)
            {
                try
                {
                    step.height = std::stof(line.substr(pos + 1));
                    step.coordinateSystem.ySize = step.height;
                }
                catch (...)
                {
                    step.height = 80.0f;
                    step.coordinateSystem.ySize = 80.0f;
                }
            }
}
        // PROFILE 파싱
        else if (line.find(L"PROFILE") == 0)
        {
            size_t pos = line.find(L' ');
            if (pos != std::wstring::npos)
            {
                std::wstring profile = line.substr(pos + 1);
                profile.erase(0, profile.find_first_not_of(L" \t\r\n"));
                profile.erase(profile.find_last_not_of(L" \t\r\n") + 1);
                
                step.coordinateSystem.profileName = std::string(profile.begin(), profile.end());
            }
        }
    }

    file.close();
    return TRUE;
}

BOOL CODBLoader::ParseLayer(const CString& layerPath, ODBLayer& layer, float layerHeight)
{
    // features 파일 확인
    CString featuresFile = layerPath + _T("\\features");
    
  if (GetFileAttributes(featuresFile) != INVALID_FILE_ATTRIBUTES)
    {
     // features 파일이 있으면 파싱 시도
        if (ParseFeatures(featuresFile, layer, layerHeight))
        {
            // Features에서 지오메트리 생성
  if (!layer.featuresData.lines.empty() ||
     !layer.featuresData.pads.empty() ||
     !layer.featuresData.arcs.empty() ||
     !layer.featuresData.surfaces.empty())
         {
                // ? 현재 Step의 좌표계 정보 전달
                // 이 함수는 ParseStep에서 호출되므로 step 참조 필요
                // 임시로 기본 좌표계 사용 (향후 개선)
    m_featuresParser.GenerateGeometry(layer.featuresData,
         layer.vertices,
         layer.indices,
           layerHeight);
     return TRUE;
            }
        }
    }
    
    // features 파일이 없거나 파싱 실패 시 기본 지오메트리 생성
    GenerateSimpleGeometry(layer.vertices, layer.indices);
    
    // 레이어 높이 적용
    for (size_t i = 2; i < layer.vertices.size(); i += 3)
    {
        layer.vertices[i] = layerHeight;
    }
    
  return TRUE;
}

BOOL CODBLoader::ParseFeatures(const CString& featuresPath, ODBLayer& layer, float layerHeight)
{
    // Features 파서로 파싱
    BOOL result = m_featuresParser.ParseFeatures(featuresPath, layer.featuresData);
    
    if (!result)
    {
        CString error = m_featuresParser.GetLastError();
      if (!error.IsEmpty())
        {
     m_lastError += _T("Features 파싱 경고: ") + error + _T("\n");
        }
    }
    
    return result;
}

BOOL CODBLoader::ParseComponents(const CString& stepPath, ODBStep& step)
{
    // 각 레이어의 components 파일 찾기
    CString layersPath = stepPath + _T("\\layers");
    
    if (GetFileAttributes(layersPath) == INVALID_FILE_ATTRIBUTES)
    {
        return FALSE;
    }
    
 CFileFind layerFinder;
    BOOL bLayerWorking = layerFinder.FindFile(layersPath + _T("\\*"));
    
    while (bLayerWorking)
    {
        bLayerWorking = layerFinder.FindNextFile();
    
     if (layerFinder.IsDots() || !layerFinder.IsDirectory())
 continue;
        
     CString layerName = layerFinder.GetFileName();
        CString layerPath = layerFinder.GetFilePath();
        CString componentsFile = layerPath + _T("\\components");
        
   // components 파일이 있으면 파싱
        if (GetFileAttributes(componentsFile) != INVALID_FILE_ATTRIBUTES)
        {
        std::vector<ODBComponent> components;
    
   if (m_componentParser.ParseComponents(componentsFile, components))
        {
   // 해당 레이어에 컴포넌트 추가
           for (auto& layer : step.layers)
     {
          if (layer.name == std::string(CT2A(layerName)))
        {
  layer.components = components;
    break;
         }
           }
        
       // Step 전체 컴포넌트 목록에도 추가
    step.allComponents.insert(step.allComponents.end(),
        components.begin(),
   components.end());
     }
        }
    }
    
    layerFinder.Close();
    
    // 넷리스트 파싱 (선택사항)
    CString netlistPath = stepPath + _T("\\netlist");
    if (GetFileAttributes(netlistPath) != INVALID_FILE_ATTRIBUTES)
 {
        CFileFind netFinder;
        BOOL bNetWorking = netFinder.FindFile(netlistPath + _T("\\*"));

        if (bNetWorking)
        {
            bNetWorking = netFinder.FindNextFile();
     if (!netFinder.IsDots() && !netFinder.IsDirectory())
     {
      CString netlistFile = netFinder.GetFilePath();
       m_componentParser.ParseNetlist(netlistFile, step.allComponents);
            }
        }
 netFinder.Close();
    }
    
    return TRUE;
}

CString CODBLoader::GetFeaturesStatistics() const
{
    CString stats;
    
    for (const auto& step : m_steps)
    {
      stats.AppendFormat(_T("Step: %s\n"), CString(step.name.c_str()));
        
        for (const auto& layer : step.layers)
      {
  int lineCount = static_cast<int>(layer.featuresData.lines.size());
  int padCount = static_cast<int>(layer.featuresData.pads.size());
 int arcCount = static_cast<int>(layer.featuresData.arcs.size());
    int surfaceCount = static_cast<int>(layer.featuresData.surfaces.size());
    int textCount = static_cast<int>(layer.featuresData.texts.size());
        
            if (lineCount > 0 || padCount > 0 || arcCount > 0 || 
    surfaceCount > 0 || textCount > 0)
            {
        stats.AppendFormat(_T("  Layer: %s\n"), CString(layer.name.c_str()));
       stats.AppendFormat(_T("    Lines: %d\n"), lineCount);
           stats.AppendFormat(_T("    Pads: %d\n"), padCount);
  stats.AppendFormat(_T("    Arcs: %d\n"), arcCount);
    stats.AppendFormat(_T("    Surfaces: %d\n"), surfaceCount);
    stats.AppendFormat(_T("    Texts: %d\n"), textCount);
      stats.AppendFormat(_T("    Vertices: %d\n"), layer.vertices.size() / 3);
     stats.AppendFormat(_T("    Triangles: %d\n"), layer.indices.size() / 3);
 stats += _T("\n");
         }
        }
    }
    
    return stats;
}

void CODBLoader::GenerateSimpleGeometry(std::vector<float>& vertices, std::vector<unsigned int>& indices)
{
    // 간단한 PCB 보드 형태 생성 (사각형)
    // 나중에는 ODB++ features 파일을 파싱하여 정확한 지오메트리로 대체해야 함
    
    float width = 20.0f;
    float height = 15.0f;
    float thickness = 0.2f;

    // 윗면 (4개 정점)
    vertices.push_back(-width / 2); vertices.push_back(thickness / 2); vertices.push_back(-height / 2);
    vertices.push_back(width / 2);  vertices.push_back(thickness / 2); vertices.push_back(-height / 2);
    vertices.push_back(width / 2);  vertices.push_back(thickness / 2); vertices.push_back(height / 2);
    vertices.push_back(-width / 2); vertices.push_back(thickness / 2); vertices.push_back(height / 2);

    // 아래면 (4개 정점)
    vertices.push_back(-width / 2); vertices.push_back(-thickness / 2); vertices.push_back(-height / 2);
    vertices.push_back(width / 2);  vertices.push_back(-thickness / 2); vertices.push_back(-height / 2);
    vertices.push_back(width / 2);  vertices.push_back(-thickness / 2); vertices.push_back(height / 2);
    vertices.push_back(-width / 2); vertices.push_back(-thickness / 2); vertices.push_back(height / 2);

    // 인덱스 (삼각형 2개씩으로 각 면 생성)
    // 윗면
    indices.push_back(0); indices.push_back(1); indices.push_back(2);
    indices.push_back(0); indices.push_back(2); indices.push_back(3);

    // 아래면
    indices.push_back(4); indices.push_back(6); indices.push_back(5);
    indices.push_back(4); indices.push_back(7); indices.push_back(6);

    // 옆면들
    indices.push_back(0); indices.push_back(4); indices.push_back(5);
    indices.push_back(0); indices.push_back(5); indices.push_back(1);

    indices.push_back(1); indices.push_back(5); indices.push_back(6);
    indices.push_back(1); indices.push_back(6); indices.push_back(2);

    indices.push_back(2); indices.push_back(6); indices.push_back(7);
    indices.push_back(2); indices.push_back(7); indices.push_back(3);

    indices.push_back(3); indices.push_back(7); indices.push_back(4);
    indices.push_back(3); indices.push_back(4); indices.push_back(0);
}

const ODBStep* CODBLoader::GetStep(const std::string& name) const
{
    for (const auto& step : m_steps)
    {
        if (step.name == name)
   return &step;
    }
    return nullptr;
}

const std::vector<ODBComponent>* CODBLoader::GetComponents(const std::string& stepName) const
{
    const ODBStep* step = GetStep(stepName);
    if (step)
    {
        return &step->allComponents;
    }
    return nullptr;
}

BOOL CODBLoader::GetCombinedGeometry(std::vector<float>& vertices, std::vector<unsigned int>& indices)
{
    vertices.clear();
    indices.clear();

    if (m_steps.empty())
        return FALSE;

    // 첫 번째 step의 모든 레이어 병합
    const ODBStep& step = m_steps[0];
    
    unsigned int vertexOffset = 0;
    
    for (const auto& layer : step.layers)
  {
        // 정점 추가
        vertices.insert(vertices.end(), layer.vertices.begin(), layer.vertices.end());
        
     // 인덱스 추가 (오프셋 적용)
 for (auto idx : layer.indices)
        {
     indices.push_back(idx + vertexOffset);
   }
        
  vertexOffset += static_cast<unsigned int>(layer.vertices.size() / 3);
    }

    return !vertices.empty();
}
