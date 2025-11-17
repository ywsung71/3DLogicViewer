#pragma once

// ODB++ 로더 디버깅 헬퍼 클래스
class CODBLoaderDebug
{
public:
    // 디렉토리 구조 분석
    static CString AnalyzeDirectory(const CString& path)
    {
    CString result;
        result += _T("=== 디렉토리 분석 ===\n\n");
        
      // 경로 존재 확인
        DWORD dwAttrib = GetFileAttributes(path);
   if (dwAttrib == INVALID_FILE_ATTRIBUTES)
        {
            result += _T("? 경로가 존재하지 않습니다\n");
         return result;
     }
        
   if (!(dwAttrib & FILE_ATTRIBUTE_DIRECTORY))
        {
      result += _T("? 디렉토리가 아닙니다\n");
         return result;
        }
    
        result += _T("? 유효한 디렉토리\n\n");
        
        // ODB++ 구조 확인
        result += _T("--- ODB++ 구조 확인 ---\n");
        
        // matrix 확인
        CString matrixPath = path + _T("\\matrix");
        if (GetFileAttributes(matrixPath) != INVALID_FILE_ATTRIBUTES)
        {
  result += _T("? matrix 디렉토리 존재\n");
  
        // matrix 파일 확인
            CString matrixFile = matrixPath + _T("\\matrix");
         if (GetFileAttributes(matrixFile) != INVALID_FILE_ATTRIBUTES)
     {
     result += _T("  ? matrix 파일 존재\n");
      }
    else
       {
        result += _T("  ? matrix 파일 없음\n");
  }
        }
        else
        {
    result += _T("? matrix 디렉토리 없음\n");
        }
        
// steps 확인
        CString stepsPath = path + _T("\\steps");
        if (GetFileAttributes(stepsPath) != INVALID_FILE_ATTRIBUTES)
        {
            result += _T("? steps 디렉토리 존재\n");
       
    // steps 내부 서브디렉토리 확인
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
   result.AppendFormat(_T("  ? Step: %s\n"), stepName);
      
    // layers 확인
                CString layersPath = finder.GetFilePath() + _T("\\layers");
if (GetFileAttributes(layersPath) != INVALID_FILE_ATTRIBUTES)
        {
    result += _T("    ? layers 디렉토리 존재\n");
  
          // 레이어 파일 개수 확인
      CFileFind layerFinder;
          BOOL bLayerWorking = layerFinder.FindFile(layersPath + _T("\\*"));
   int layerCount = 0;
              
         while (bLayerWorking)
               {
     bLayerWorking = layerFinder.FindNextFile();
             if (layerFinder.IsDots() || layerFinder.IsDirectory())
        continue;
            layerCount++;
    }
          layerFinder.Close();
           
   result.AppendFormat(_T("    레이어 파일 개수: %d\n"), layerCount);
 }
          else
 {
          result += _T("    ? layers 디렉토리 없음\n");
}
  }
     finder.Close();
      
     result.AppendFormat(_T("  총 Step 개수: %d\n"), stepCount);
     }
        else
        {
            result += _T("? steps 디렉토리 없음\n");
        }
        
        // 일반 파일 개수 확인
     result += _T("\n--- 디렉토리 내용 ---\n");
        CFileFind allFinder;
BOOL bWorking = allFinder.FindFile(path + _T("\\*.*"));
        int fileCount = 0;
     int dirCount = 0;
     
        while (bWorking)
   {
            bWorking = allFinder.FindNextFile();
    if (allFinder.IsDots())
         continue;
        
         if (allFinder.IsDirectory())
      dirCount++;
            else
              fileCount++;
        }
        allFinder.Close();
    
 result.AppendFormat(_T("파일 개수: %d\n"), fileCount);
        result.AppendFormat(_T("디렉토리 개수: %d\n"), dirCount);
        
      return result;
    }
    
    // ODB 로더 상태 확인
    static CString GetLoaderStatus(const CODBLoader& loader)
    {
        CString result;
        result += _T("=== 로더 상태 ===\n\n");
        
        const auto& steps = loader.GetSteps();
      result.AppendFormat(_T("로드된 Step 개수: %d\n\n"), steps.size());
        
 for (size_t i = 0; i < steps.size(); i++)
        {
            const auto& step = steps[i];
            result.AppendFormat(_T("Step %d: %s\n"), i + 1, CString(step.name.c_str()));
 result.AppendFormat(_T("  레이어 개수: %d\n"), step.layers.size());
 
  for (size_t j = 0; j < step.layers.size(); j++)
          {
            const auto& layer = step.layers[j];
result.AppendFormat(_T("    레이어 %d: %s\n"), j + 1, CString(layer.name.c_str()));
                result.AppendFormat(_T("정점: %d개\n"), layer.vertices.size() / 3);
         result.AppendFormat(_T("  삼각형: %d개\n"), layer.indices.size() / 3);
      }
        }
        
        return result;
    }
};
