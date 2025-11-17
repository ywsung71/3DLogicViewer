#include "pch.h"
#include "ODBSampleGenerator.h"
#include <fstream>

BOOL CODBSampleGenerator::GenerateSampleODB(const CString& outputPath, 
           SamplePlacementStrategy strategy)
{
    CString basePath = outputPath + _T("\\sample_odb");
  
    // 기본 디렉토리 생성
  if (!CreateDirectory(basePath))
        return FALSE;
    
    // matrix 디렉토리
    CString matrixPath = basePath + _T("\\matrix");
    if (!CreateDirectory(matrixPath))
        return FALSE;
    GenerateMatrix(matrixPath);
    
    // steps 디렉토리
  CString stepsPath = basePath + _T("\\steps");
    if (!CreateDirectory(stepsPath))
        return FALSE;
    
    // pcb step 생성
    CString stepPath = stepsPath + _T("\\pcb");
    if (!CreateDirectory(stepPath))
        return FALSE;
    
    GenerateStepHeader(stepPath);
    GenerateProfile(stepPath);
    
    // layers 디렉토리
    CString layersPath = stepPath + _T("\\layers");
    if (!CreateDirectory(layersPath))
return FALSE;
    
 // 각 레이어 생성
    CString layerNames[] = { _T("top"), _T("gnd"), _T("power"), _T("bottom") };
    
    for (int i = 0; i < 4; i++)
    {
        CString layerPath = layersPath + _T("\\") + layerNames[i];
        if (!CreateDirectory(layerPath))
       return FALSE;
        
        GenerateFeatures(layerPath, layerNames[i]);
        
        // top과 bottom 레이어에만 컴포넌트 추가
    if (i == 0 || i == 3)
        {
            GenerateComponents(layerPath, strategy);
        }
    }
    
    // netlist 디렉토리
    CString netlistPath = stepPath + _T("\\netlist");
    if (!CreateDirectory(netlistPath))
        return FALSE;
    
    GenerateNetlist(netlistPath);
    
    return TRUE;
}

BOOL CODBSampleGenerator::CreateDirectory(const CString& path)
{
    if (GetFileAttributes(path) != INVALID_FILE_ATTRIBUTES)
        return TRUE; // 이미 존재함
    
    return ::CreateDirectory(path, NULL);
}

BOOL CODBSampleGenerator::WriteTextFile(const CString& filePath, const CString& content)
{
    std::ofstream file(filePath, std::ios::out);
    if (!file.is_open())
        return FALSE;
    
    // CString을 std::string으로 변환
    CT2A utf8(content, CP_UTF8);
    file << std::string(utf8);
    file.close();
    
    return TRUE;
}

BOOL CODBSampleGenerator::GenerateMatrix(const CString& path)
{
    CString content;
 content += _T("#\n");
    content += _T("# ODB++ Matrix file\n");
    content += _T("#\n");
    content += _T("\n");
    content += _T("LAYER top SIGNAL POSITIVE BOARD\n");
    content += _T("LAYER gnd POWER_GROUND NEGATIVE BOARD\n");
    content += _T("LAYER power POWER_GROUND POSITIVE BOARD\n");
    content += _T("LAYER bottom SIGNAL POSITIVE BOARD\n");
    
  return WriteTextFile(path + _T("\\matrix"), content);
}

BOOL CODBSampleGenerator::GenerateStepHeader(const CString& path)
{
  CString content;
    content += _T("#\n");
    content += _T("# Step header\n");
    content += _T("#\n");
    content += _T("# ODB++ 좌표계 정보\n");
    content += _T("# - 원점: (X_DATUM, Y_DATUM) = 좌하단\n");
    content += _T("# - 크기: X_SIZE x Y_SIZE\n");
    content += _T("# - 단위: UNITS (MM/INCH/MIL)\n");
    content += _T("#\n");
    content += _T("\n");
    content += _T("UNITS MM\n");
    content += _T("PROFILE pcb_profile\n");
    content += _T("X_DATUM 0.0\n");    // ? 원점 X (좌하단)
    content += _T("Y_DATUM 0.0\n");    // ? 원점 Y (좌하단)
    content += _T("X_SIZE 100.0\n");   // 폭
    content += _T("Y_SIZE 80.0\n");    // 높이

    return WriteTextFile(path + _T("\\stephdr"), content);
}

BOOL CODBSampleGenerator::GenerateProfile(const CString& path)
{
    CString content;
    content += _T("#\n");
    content += _T("# Profile - PCB outline\n");
 content += _T("#\n");
    content += _T("\n");
    content += _T("S 1 0\n");
    content += _T("OB 0 0\n");
    content += _T("OS 100 0\n");
    content += _T("OS 100 80\n");
    content += _T("OS 0 80\n");
    content += _T("OS 0 0\n");
    content += _T("OE\n");
    
  return WriteTextFile(path + _T("\\profile"), content);
}

BOOL CODBSampleGenerator::GenerateFeatures(const CString& path, const CString& layerName)
{
  CString content;
    content += _T("#\n");
    content += _T("# Features file for layer: ") + layerName + _T("\n");
    content += _T("#\n");
    content += _T("# PCB Size: 100mm x 80mm (centered coordinate system)\n");
    content += _T("#\n");
    content += _T("\n");
    
    // PCB 중앙 기준 좌표 (50, 40)
    // 샘플 패드를 PCB 전체에 골고루 배치
    content += _T("# Pads (distributed across PCB)\n");
    content += _T("P 20.0 20.0 r50 P 0.0 N\n");   // 좌하단
    content += _T("P 50.0 40.0 r50 P 0.0 N\n");   // 중앙
    content += _T("P 80.0 60.0 r50 P 0.0 N\n");   // 우상단
    content += _T("P 30.0 60.0 r50 P 0.0 N\n");   // 좌상단
    content += _T("P 70.0 20.0 r50 P 0.0 N\n");   // 우하단
    
    // 샘플 라인 추가 (PCB 중앙을 가로지르는 배선)
    content += _T("\n# Lines (traces across PCB)\n");
    content += _T("L 20.0 20.0 50.0 40.0 r10 P\n");  // 좌하단 → 중앙
    content += _T("L 50.0 40.0 80.0 60.0 r10 P\n");  // 중앙 → 우상단
    content += _T("L 30.0 60.0 50.0 40.0 r10 P\n");  // 좌상단 → 중앙
    content += _T("L 50.0 40.0 70.0 20.0 r10 P\n");  // 중앙 → 우하단
    
    return WriteTextFile(path + _T("\\features"), content);
}

BOOL CODBSampleGenerator::GenerateComponents(const CString& path, 
     SamplePlacementStrategy strategy)
{
    CString content;
    content += _T("#\n");
    content += _T("# Components file\n");
 content += _T("# PCB Size: 100mm x 80mm, Center: (50, 40)\n");
    content += _T("#\n");
    content += _T("\n");
    
    // 배치 전략에 따라 생성
    switch (strategy)
    {
    case SamplePlacementStrategy::GRID:
  GenerateGridPlacement(content);
  break;
    
    case SamplePlacementStrategy::SIGNAL_FLOW:
    GenerateSignalFlowPlacement(content);
        break;
  
    case SamplePlacementStrategy::UNIFORM:
 GenerateUniformPlacement(content);
  break;
    
    case SamplePlacementStrategy::THERMAL:
    GenerateThermalPlacement(content);
   break;

    case SamplePlacementStrategy::MANUAL:
    default:
        GenerateManualPlacement(content);
  break;
    }
    
    return WriteTextFile(path + _T("\\components"), content);
}

void CODBSampleGenerator::GenerateManualPlacement(CString& content)
{
    // 기존 수동 배치 코드 (현재 thermal과 동일)
    GenerateThermalPlacement(content);
}

void CODBSampleGenerator::GenerateGridPlacement(CString& content)
{
    // 그리드 배치: 5mm 간격
  float gridSpacing = 10.0f;
    float offsetX = 15.0f;
    float offsetY = 20.0f;
    
    // 저항 R1 - (0,0)
    content += _T("CMP R1\n");
    content += _T("  PKG R0402\n");
    content += _T("  PRP .comp_part_number RC0402FR-0710KL\n");
  content += _T("  PRP .comp_value 10K\n");
    content += _T("  PRP .comp_mount_type SMT\n");
    content.AppendFormat(_T("  TOP %.1f %.1f 0.0 N\n"), offsetX, offsetY);
    content.AppendFormat(_T("  TOPP 1 %.1f %.1f\n"), offsetX - 1, offsetY);
    content.AppendFormat(_T("  TOPP 2 %.1f %.1f\n"), offsetX + 1, offsetY);
    content += _T("ECMP\n\n");
    
    // 저항 R2 - (1,0)
    content += _T("CMP R2\n");
    content += _T("  PKG R0402\n");
  content += _T("  PRP .comp_part_number RC0402FR-071KL\n");
    content += _T("  PRP .comp_value 1K\n");
    content += _T("  PRP .comp_mount_type SMT\n");
    content.AppendFormat(_T("  TOP %.1f %.1f 0.0 N\n"), offsetX + gridSpacing, offsetY);
    content.AppendFormat(_T("  TOPP 1 %.1f %.1f\n"), offsetX + gridSpacing - 1, offsetY);
    content.AppendFormat(_T("  TOPP 2 %.1f %.1f\n"), offsetX + gridSpacing + 1, offsetY);
    content += _T("ECMP\n\n");
    
    // 캐퍼시터 C1 - (0,1)
    content += _T("CMP C1\n");
    content += _T("  PKG C0402\n");
    content += _T("  PRP .comp_part_number GRM155R71C104KA88D\n");
    content += _T("  PRP .comp_value 100nF\n");
    content += _T("  PRP .comp_mount_type SMT\n");
    content.AppendFormat(_T("  TOP %.1f %.1f 90.0 N\n"), offsetX, offsetY + gridSpacing);
 content.AppendFormat(_T("  TOPP 1 %.1f %.1f\n"), offsetX, offsetY + gridSpacing - 1);
    content.AppendFormat(_T("  TOPP 2 %.1f %.1f\n"), offsetX, offsetY + gridSpacing + 1);
    content += _T("ECMP\n\n");
    
    // IC U1 - (1,1)
    content += _T("CMP U1\n");
    content += _T("  PKG QFN16\n");
 content += _T("  PRP .comp_part_number ATMEGA328P-AU\n");
    content += _T("  PRP .comp_value ATMEGA328P\n");
    content += _T("  PRP .comp_mount_type SMT\n");
    float icX = offsetX + gridSpacing;
    float icY = offsetY + gridSpacing;
    content.AppendFormat(_T("  TOP %.1f %.1f 0.0 N\n"), icX, icY);
    content.AppendFormat(_T("  TOPP 1 %.1f %.1f\n"), icX - 2, icY - 2);
    content.AppendFormat(_T("  TOPP 2 %.1f %.1f\n"), icX - 2, icY - 1);
    content.AppendFormat(_T("  TOPP 3 %.1f %.1f\n"), icX - 2, icY);
    content.AppendFormat(_T("  TOPP 4 %.1f %.1f\n"), icX - 2, icY + 1);
  content.AppendFormat(_T("  TOPP 5 %.1f %.1f\n"), icX - 1, icY + 2);
    content.AppendFormat(_T("  TOPP 6 %.1f %.1f\n"), icX, icY + 2);
    content.AppendFormat(_T("  TOPP 7 %.1f %.1f\n"), icX + 1, icY + 2);
    content.AppendFormat(_T("  TOPP 8 %.1f %.1f\n"), icX + 2, icY + 2);
    content.AppendFormat(_T("  TOPP 9 %.1f %.1f\n"), icX + 2, icY + 1);
    content.AppendFormat(_T("  TOPP 10 %.1f %.1f\n"), icX + 2, icY);
    content.AppendFormat(_T("  TOPP 11 %.1f %.1f\n"), icX + 2, icY - 1);
    content.AppendFormat(_T("  TOPP 12 %.1f %.1f\n"), icX + 2, icY - 2);
    content.AppendFormat(_T("  TOPP 13 %.1f %.1f\n"), icX + 1, icY - 2);
    content.AppendFormat(_T("  TOPP 14 %.1f %.1f\n"), icX, icY - 2);
    content.AppendFormat(_T("  TOPP 15 %.1f %.1f\n"), icX - 1, icY - 2);
  content.AppendFormat(_T("  TOPP 16 %.1f %.1f\n"), icX - 2, icY - 2);
    content += _T("ECMP\n\n");
    
    // 커넥터 J1 - (0,2)
 content += _T("CMP J1\n");
    content += _T("  PKG HDR1X4\n");
    content += _T("  PRP .comp_part_number TSW-104-07-G-S\n");
    content += _T("  PRP .comp_value CONN_01X04\n");
    content += _T("  PRP .comp_mount_type THT\n");
    float jX = offsetX;
    float jY = offsetY + gridSpacing * 2;
    content.AppendFormat(_T("  TOP %.1f %.1f 0.0 N\n"), jX, jY);
    content.AppendFormat(_T("  TOPP 1 %.1f %.1f\n"), jX, jY - 3);
    content.AppendFormat(_T("  TOPP 2 %.1f %.1f\n"), jX, jY - 1);
    content.AppendFormat(_T("  TOPP 3 %.1f %.1f\n"), jX, jY + 1);
    content.AppendFormat(_T("  TOPP 4 %.1f %.1f\n"), jX, jY + 3);
    content += _T("ECMP\n");
}

BOOL CODBSampleGenerator::GenerateNetlist(const CString& path)
{
    CString content;
    content += _T("#\n");
    content += _T("# Netlist file\n");
    content += _T("#\n");
    content += _T("\n");
    
    // GND 넷
    content += _T("$GND\n");
    content += _T("  C U1 7\n");
    content += _T("  C C1 2\n");
    content += _T("  C J1 4\n");
  content += _T("$\n");
    content += _T("\n");
    
 // VCC 넷
    content += _T("$VCC\n");
    content += _T("  C U1 8\n");
    content += _T("  C C1 1\n");
    content += _T("  C J1 1\n");
    content += _T("$\n");
    content += _T("\n");
    
    // 신호 넷
    content += _T("$LED1\n");
    content += _T("  C U1 1\n");
    content += _T("  C R1 1\n");
    content += _T("$\n");
    content += _T("\n");
    
    content += _T("$LED2\n");
    content += _T("  C U1 2\n");
    content += _T("  C R2 1\n");
    content += _T("$\n");
    content += _T("\n");
    
    content += _T("$TX\n");
    content += _T("  C U1 3\n");
    content += _T("  C J1 2\n");
    content += _T("$\n");
    content += _T("\n");
    
    content += _T("$RX\n");
    content += _T("  C U1 4\n");
    content += _T("  C J1 3\n");
    content += _T("$\n");
    
    return WriteTextFile(path + _T("\\cadnet"), content);
}

void CODBSampleGenerator::GenerateThermalPlacement(CString& content)
{
    // 열 관리 기반 배치 (기존 코드)
    // 저항 R1 - 좌측 하단
    content += _T("CMP R1\n");
    content += _T("  PKG R0402\n");
    content += _T("  PRP .comp_part_number RC0402FR-0710KL\n");
    content += _T("  PRP .comp_value 10K\n");
    content += _T("  PRP .comp_mount_type SMT\n");
    content += _T("  TOP 25.0 25.0 0.0 N\n");
    content += _T("  TOPP 1 24.0 25.0\n");
    content += _T("  TOPP 2 26.0 25.0\n");
    content += _T("ECMP\n\n");
    
    // 저항 R2 - 좌측 중단
    content += _T("CMP R2\n");
    content += _T("  PKG R0402\n");
content += _T("  PRP .comp_part_number RC0402FR-071KL\n");
    content += _T("  PRP .comp_value 1K\n");
    content += _T("  PRP .comp_mount_type SMT\n");
    content += _T("  TOP 25.0 40.0 0.0 N\n");
    content += _T("  TOPP 1 24.0 40.0\n");
    content += _T("  TOPP 2 26.0 40.0\n");
    content += _T("ECMP\n\n");
    
    // 캐패시터 C1 - 중앙 하단
    content += _T("CMP C1\n");
    content += _T("  PKG C0402\n");
    content += _T("  PRP .comp_part_number GRM155R71C104KA88D\n");
    content += _T("  PRP .comp_value 100nF\n");
    content += _T("  PRP .comp_mount_type SMT\n");
    content += _T("  TOP 50.0 25.0 90.0 N\n");
    content += _T("  TOPP 1 50.0 24.0\n");
    content += _T("  TOPP 2 50.0 26.0\n");
    content += _T("ECMP\n\n");
    
 // IC U1 - PCB 중앙
    content += _T("CMP U1\n");
    content += _T("  PKG QFN16\n");
    content += _T("  PRP .comp_part_number ATMEGA328P-AU\n");
    content += _T("  PRP .comp_value ATMEGA328P\n");
    content += _T("  PRP .comp_mount_type SMT\n");
    content += _T("  TOP 50.0 40.0 0.0 N\n");
    content += _T("  TOPP 1 48.0 38.0\n");
    content += _T("  TOPP 2 48.0 39.0\n");
content += _T("  TOPP 3 48.0 40.0\n");
    content += _T("  TOPP 4 48.0 41.0\n");
    content += _T("  TOPP 5 49.0 42.0\n");
    content += _T("  TOPP 6 50.0 42.0\n");
    content += _T("  TOPP 7 51.0 42.0\n");
    content += _T("  TOPP 8 52.0 42.0\n");
    content += _T("  TOPP 9 52.0 41.0\n");
    content += _T("  TOPP 10 52.0 40.0\n");
    content += _T("  TOPP 11 52.0 39.0\n");
    content += _T("  TOPP 12 52.0 38.0\n");
    content += _T("  TOPP 13 51.0 38.0\n");
    content += _T("  TOPP 14 50.0 38.0\n");
    content += _T("  TOPP 15 49.0 38.0\n");
    content += _T("  TOPP 16 48.0 38.0\n");
    content += _T("ECMP\n\n");
    
    // 커넥터 J1 - 우측 상단
    content += _T("CMP J1\n");
    content += _T("  PKG HDR1X4\n");
    content += _T("  PRP .comp_part_number TSW-104-07-G-S\n");
    content += _T("  PRP .comp_value CONN_01X04\n");
    content += _T("  PRP .comp_mount_type THT\n");
    content += _T("  TOP 75.0 55.0 0.0 N\n");
    content += _T("  TOPP 1 75.0 52.0\n");
    content += _T("  TOPP 2 75.0 54.0\n");
    content += _T("  TOPP 3 75.0 56.0\n");
    content += _T("  TOPP 4 75.0 58.0\n");
    content += _T("ECMP\n");
}

void CODBSampleGenerator::GenerateSignalFlowPlacement(CString& content)
{
    // 신호 흐름: 좌→우
    float stepX = 20.0f;
    float baseY = 40.0f;
    
    // Stage 1: Input Connector (좌측)
    content += _T("CMP J1\n");
    content += _T("  PKG HDR1X4\n");
    content += _T("  PRP .comp_part_number TSW-104-07-G-S\n");
    content += _T("  PRP .comp_value CONN_01X04\n");
    content += _T("  PRP .comp_mount_type THT\n");
    content.AppendFormat(_T("TOP %.1f %.1f 0.0 N\n"), stepX * 1, baseY);
    content.AppendFormat(_T("  TOPP 1 %.1f %.1f\n"), stepX * 1, baseY - 3);
    content.AppendFormat(_T("  TOPP 2 %.1f %.1f\n"), stepX * 1, baseY - 1);
    content.AppendFormat(_T("  TOPP 3 %.1f %.1f\n"), stepX * 1, baseY + 1);
  content.AppendFormat(_T("  TOPP 4 %.1f %.1f\n"), stepX * 1, baseY + 3);
    content += _T("ECMP\n\n");
    
    // Stage 2: Decoupling Cap
    content += _T("CMP C1\n");
    content += _T("  PKG C0402\n");
    content += _T("  PRP .comp_part_number GRM155R71C104KA88D\n");
    content += _T("  PRP .comp_value 100nF\n");
    content += _T("  PRP .comp_mount_type SMT\n");
    content.AppendFormat(_T("  TOP %.1f %.1f 90.0 N\n"), stepX * 2, baseY);
    content.AppendFormat(_T("  TOPP 1 %.1f %.1f\n"), stepX * 2, baseY - 1);
    content.AppendFormat(_T("  TOPP 2 %.1f %.1f\n"), stepX * 2, baseY + 1);
    content += _T("ECMP\n\n");
    
 // Stage 3: IC (중앙)
    content += _T("CMP U1\n");
  content += _T("  PKG QFN16\n");
    content += _T("  PRP .comp_part_number ATMEGA328P-AU\n");
    content += _T("  PRP .comp_value ATMEGA328P\n");
    content += _T("  PRP .comp_mount_type SMT\n");
    float icX = stepX * 3;
    content.AppendFormat(_T("  TOP %.1f %.1f 0.0 N\n"), icX, baseY);
    content.AppendFormat(_T("  TOPP 1 %.1f %.1f\n"), icX - 2, baseY - 2);
    content.AppendFormat(_T("  TOPP 2 %.1f %.1f\n"), icX - 2, baseY - 1);
    content.AppendFormat(_T("  TOPP 3 %.1f %.1f\n"), icX - 2, baseY);
    content.AppendFormat(_T("  TOPP 4 %.1f %.1f\n"), icX - 2, baseY + 1);
    content.AppendFormat(_T("  TOPP 5 %.1f %.1f\n"), icX - 1, baseY + 2);
    content.AppendFormat(_T("  TOPP 6 %.1f %.1f\n"), icX, baseY + 2);
    content.AppendFormat(_T("  TOPP 7 %.1f %.1f\n"), icX + 1, baseY + 2);
    content.AppendFormat(_T("  TOPP 8 %.1f %.1f\n"), icX + 2, baseY + 2);
    content.AppendFormat(_T("  TOPP 9 %.1f %.1f\n"), icX + 2, baseY + 1);
    content.AppendFormat(_T("  TOPP 10 %.1f %.1f\n"), icX + 2, baseY);
    content.AppendFormat(_T("  TOPP 11 %.1f %.1f\n"), icX + 2, baseY - 1);
    content.AppendFormat(_T("  TOPP 12 %.1f %.1f\n"), icX + 2, baseY - 2);
    content.AppendFormat(_T("  TOPP 13 %.1f %.1f\n"), icX + 1, baseY - 2);
    content.AppendFormat(_T("  TOPP 14 %.1f %.1f\n"), icX, baseY - 2);
    content.AppendFormat(_T("  TOPP 15 %.1f %.1f\n"), icX - 1, baseY - 2);
    content.AppendFormat(_T("  TOPP 16 %.1f %.1f\n"), icX - 2, baseY - 2);
    content += _T("ECMP\n\n");
    
    // Stage 4: LED Resistors
content += _T("CMP R1\n");
    content += _T("  PKG R0402\n");
    content += _T("  PRP .comp_part_number RC0402FR-0710KL\n");
    content += _T("  PRP .comp_value 10K\n");
    content += _T("  PRP .comp_mount_type SMT\n");
    content.AppendFormat(_T("  TOP %.1f %.1f 0.0 N\n"), stepX * 4, baseY - 5);
    content.AppendFormat(_T("  TOPP 1 %.1f %.1f\n"), stepX * 4 - 1, baseY - 5);
    content.AppendFormat(_T("  TOPP 2 %.1f %.1f\n"), stepX * 4 + 1, baseY - 5);
    content += _T("ECMP\n\n");
    
    content += _T("CMP R2\n");
    content += _T("  PKG R0402\n");
 content += _T("  PRP .comp_part_number RC0402FR-071KL\n");
    content += _T("  PRP .comp_value 1K\n");
    content += _T("  PRP .comp_mount_type SMT\n");
    content.AppendFormat(_T("  TOP %.1f %.1f 0.0 N\n"), stepX * 4, baseY + 5);
    content.AppendFormat(_T("  TOPP 1 %.1f %.1f\n"), stepX * 4 - 1, baseY + 5);
    content.AppendFormat(_T("  TOPP 2 %.1f %.1f\n"), stepX * 4 + 1, baseY + 5);
    content += _T("ECMP\n");
}

void CODBSampleGenerator::GenerateUniformPlacement(CString& content)
{
    // 균등 분산: 격자 기반이지만 더 넓은 간격
    float marginX = 20.0f;
    float marginY = 20.0f;
    float stepX = (100.0f - 2 * marginX) / 2.0f;  // 3열
    float stepY = (80.0f - 2 * marginY) / 1.0f;   // 2행  
  
    // R1 - (0,0)
    content += _T("CMP R1\n");
    content += _T("  PKG R0402\n");
    content += _T("  PRP .comp_part_number RC0402FR-0710KL\n");
    content += _T("  PRP .comp_value 10K\n");
    content += _T("  PRP .comp_mount_type SMT\n");
  content.AppendFormat(_T("  TOP %.1f %.1f 0.0 N\n"), marginX, marginY);
    content.AppendFormat(_T("  TOPP 1 %.1f %.1f\n"), marginX - 1, marginY);
 content.AppendFormat(_T("  TOPP 2 %.1f %.1f\n"), marginX + 1, marginY);
    content += _T("ECMP\n\n");
    
    // C1 - (1,0)
    content += _T("CMP C1\n");
    content += _T("  PKG C0402\n");
    content += _T("  PRP .comp_part_number GRM155R71C104KA88D\n");
    content += _T("  PRP .comp_value 100nF\n");
    content += _T("  PRP .comp_mount_type SMT\n");
    content.AppendFormat(_T("  TOP %.1f %.1f 90.0 N\n"), marginX + stepX, marginY);
    content.AppendFormat(_T("  TOPP 1 %.1f %.1f\n"), marginX + stepX, marginY - 1);
    content.AppendFormat(_T("  TOPP 2 %.1f %.1f\n"), marginX + stepX, marginY + 1);
    content += _T("ECMP\n\n");
    
    // U1 - (2,0)
    content += _T("CMP U1\n");
    content += _T("  PKG QFN16\n");
    content += _T("  PRP .comp_part_number ATMEGA328P-AU\n");
    content += _T("  PRP .comp_value ATMEGA328P\n");
    content += _T("  PRP .comp_mount_type SMT\n");
    float icX = marginX + stepX * 2;
    float icY = marginY;
    content.AppendFormat(_T("  TOP %.1f %.1f 0.0 N\n"), icX, icY);
    content.AppendFormat(_T("  TOPP 1 %.1f %.1f\n"), icX - 2, icY - 2);
    content.AppendFormat(_T("  TOPP 2 %.1f %.1f\n"), icX - 2, icY - 1);
    content.AppendFormat(_T("  TOPP 3 %.1f %.1f\n"), icX - 2, icY);
    content.AppendFormat(_T("  TOPP 4 %.1f %.1f\n"), icX - 2, icY + 1);
    content.AppendFormat(_T("  TOPP 5 %.1f %.1f\n"), icX - 1, icY + 2);
    content.AppendFormat(_T("  TOPP 6 %.1f %.1f\n"), icX, icY + 2);
    content.AppendFormat(_T("  TOPP 7 %.1f %.1f\n"), icX + 1, icY + 2);
    content.AppendFormat(_T("  TOPP 8 %.1f %.1f\n"), icX + 2, icY + 2);
    content.AppendFormat(_T("  TOPP 9 %.1f %.1f\n"), icX + 2, icY + 1);
    content.AppendFormat(_T("  TOPP 10 %.1f %.1f\n"), icX + 2, icY);
    content.AppendFormat(_T("  TOPP 11 %.1f %.1f\n"), icX + 2, icY - 1);
    content.AppendFormat(_T("  TOPP 12 %.1f %.1f\n"), icX + 2, icY - 2);
    content.AppendFormat(_T("  TOPP 13 %.1f %.1f\n"), icX + 1, icY - 2);
    content.AppendFormat(_T("  TOPP 14 %.1f %.1f\n"), icX, icY - 2);
    content.AppendFormat(_T("  TOPP 15 %.1f %.1f\n"), icX - 1, icY - 2);
    content.AppendFormat(_T("  TOPP 16 %.1f %.1f\n"), icX - 2, icY - 2);
    content += _T("ECMP\n\n");
    
    // R2 - (0,1)
    content += _T("CMP R2\n");
    content += _T("  PKG R0402\n");
    content += _T("  PRP .comp_part_number RC0402FR-071KL\n");
    content += _T("  PRP .comp_value 1K\n");
    content += _T("  PRP .comp_mount_type SMT\n");
    content.AppendFormat(_T("  TOP %.1f %.1f 0.0 N\n"), marginX, marginY + stepY);
    content.AppendFormat(_T("  TOPP 1 %.1f %.1f\n"), marginX - 1, marginY + stepY);
    content.AppendFormat(_T("TOPP 2 %.1f %.1f\n"), marginX + 1, marginY + stepY);
    content += _T("ECMP\n\n");
    
    // J1 - (1,1)
    content += _T("CMP J1\n");
    content += _T("  PKG HDR1X4\n");
    content += _T("  PRP .comp_part_number TSW-104-07-G-S\n");
    content += _T("  PRP .comp_value CONN_01X04\n");
    content += _T("  PRP .comp_mount_type THT\n");
    float jX = marginX + stepX;
    float jY = marginY + stepY;
    content.AppendFormat(_T("  TOP %.1f %.1f 0.0 N\n"), jX, jY);
    content.AppendFormat(_T("  TOPP 1 %.1f %.1f\n"), jX, jY - 3);
    content.AppendFormat(_T("  TOPP 2 %.1f %.1f\n"), jX, jY - 1);
    content.AppendFormat(_T("  TOPP 3 %.1f %.1f\n"), jX, jY + 1);
    content.AppendFormat(_T("  TOPP 4 %.1f %.1f\n"), jX, jY + 3);
    content += _T("ECMP\n");
}
