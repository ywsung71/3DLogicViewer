#pragma once

#include <atlstr.h>

// 배치 전략 열거형
enum class SamplePlacementStrategy
{
    MANUAL,      // 수동 지정 (기존)
    GRID,        // 그리드
    THERMAL,     // 열 관리
    SIGNAL_FLOW, // 신호 흐름
    UNIFORM      // 균등 분산
};

// ODB++ 샘플 데이터 생성 클래스
class CODBSampleGenerator
{
public:
    // 샘플 ODB++ 디렉토리 구조 생성
    static BOOL GenerateSampleODB(const CString& outputPath, 
  SamplePlacementStrategy strategy = SamplePlacementStrategy::THERMAL);
  
private:
    static BOOL CreateDirectory(const CString& path);
    static BOOL WriteTextFile(const CString& filePath, const CString& content);
    
    // 개별 파일 생성
    static BOOL GenerateMatrix(const CString& path);
    static BOOL GenerateStepHeader(const CString& path);
    static BOOL GenerateProfile(const CString& path);
    static BOOL GenerateFeatures(const CString& path, const CString& layerName);
    static BOOL GenerateComponents(const CString& path, SamplePlacementStrategy strategy);
    static BOOL GenerateNetlist(const CString& path);
    
    // 배치 생성 헬퍼
    static void GenerateManualPlacement(CString& content);
    static void GenerateGridPlacement(CString& content);
    static void GenerateThermalPlacement(CString& content);
    static void GenerateSignalFlowPlacement(CString& content);
    static void GenerateUniformPlacement(CString& content);
};
