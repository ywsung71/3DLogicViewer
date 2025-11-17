#pragma once

#include <string>
#include <vector>
#include "ODBFeaturesParser.h"
#include "ODBComponentParser.h"
#include "ODBCoordinateSystem.h"  // 추가

// ODB++ 레이어 구조체
struct ODBLayer
{
    std::string name;
    std::string type;
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    
    // 컴포넌트 정보
    std::vector<ODBComponent> components;
    
    // Features 데이터
    ODBFeaturesData featuresData;
};

// ODB++ Step 구조
struct ODBStep
{
    std::string name;
    float width;
    float height;
    std::string units;
    std::vector<ODBLayer> layers;
    
    // Step 전체 컴포넌트 목록
    std::vector<ODBComponent> allComponents;
    
    // ? ODB++ 좌표계 정보 추가
    ODBCoordinateSystem coordinateSystem;
};

// ODB++ 로더 클래스
class CODBLoader
{
public:
    CODBLoader();
    virtual ~CODBLoader();

    // ODB++ 디렉토리 로드
    BOOL LoadODBDirectory(const CString& path);
    
    // 데이터 접근
    const std::vector<ODBStep>& GetSteps() const { return m_steps; }
    const ODBStep* GetStep(const std::string& name) const;
    
    // 컴포넌트 정보 접근
    const std::vector<ODBComponent>* GetComponents(const std::string& stepName) const;
  
    // 전체 지오메트리 가져오기
    BOOL GetCombinedGeometry(std::vector<float>& vertices, std::vector<unsigned int>& indices);
    
    // 에러 메시지
    CString GetLastError() const { return m_lastError; }
    
    // Features 통계
    CString GetFeaturesStatistics() const;

private:
    std::vector<ODBStep> m_steps;
    CString m_lastError;
    CString m_basePath;
    
    CODBComponentParser m_componentParser;
    CODBFeaturesParser m_featuresParser;

    // 파싱 함수
    BOOL ParseMatrix(const CString& matrixPath);
    BOOL ParseSteps(const CString& stepsPath);
    BOOL ParseStep(const CString& stepPath, ODBStep& step);
    BOOL ParseStepHeader(const CString& stephdrPath, ODBStep& step);
    BOOL ParseLayer(const CString& layerPath, ODBLayer& layer, float layerHeight);
    BOOL ParseFeatures(const CString& featuresPath, ODBLayer& layer, float layerHeight);
    BOOL ParseComponents(const CString& stepPath, ODBStep& step);
    
    // 유틸리티
    void GenerateSimpleGeometry(std::vector<float>& vertices, std::vector<unsigned int>& indices);
};
