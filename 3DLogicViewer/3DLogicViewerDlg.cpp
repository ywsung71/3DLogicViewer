// 3DLogicViewerDlg.cpp: 구현 파일
//

#include "pch.h"
#include "framework.h"
#include "3DLogicViewer.h"
#include "3DLogicViewerDlg.h"
#include "afxdialogex.h"
#include "ODBLoaderDebug.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// 응용 프로그램 정보에 사용되는 CAboutDlg 대화 상자입니다.

class CAboutDlg : public CDialogEx
{
public:
	CAboutDlg();

// 대화 상자 데이터입니다.
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_ABOUTBOX };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);// DDX/DDV 지원입니다.

// 구현입니다.
protected:
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialogEx(IDD_ABOUTBOX)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
END_MESSAGE_MAP()


// CMy3DLogicViewerDlg 대화 상자



CMy3DLogicViewerDlg::CMy3DLogicViewerDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_MY3DLOGICVIEWER_DIALOG, pParent)
	, m_pPictureControl(nullptr)
	, m_nTimerID(0)
	, m_bMouseDragging(FALSE)
	, m_rotationX(30.0f)
	, m_rotationY(45.0f)
	, m_zoomFactor(1.0f)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CMy3DLogicViewerDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_LIST_LAYERS, m_layerListCtrl);
}

BEGIN_MESSAGE_MAP(CMy3DLogicViewerDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_BUTTON_LOAD_ODBP, &CMy3DLogicViewerDlg::OnBnClickedButtonLoadOdbp)
	ON_WM_TIMER()
	ON_WM_DESTROY()
	ON_WM_SIZE()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_MOUSEMOVE()
	ON_WM_MOUSEWHEEL()
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_LAYERS, &CMy3DLogicViewerDlg::OnLvnItemchangedListLayers)
	ON_BN_CLICKED(IDC_BUTTON_SHOW_ALL, &CMy3DLogicViewerDlg::OnBnClickedButtonShowAll)
	ON_BN_CLICKED(IDC_BUTTON_HIDE_ALL, &CMy3DLogicViewerDlg::OnBnClickedButtonHideAll)
END_MESSAGE_MAP()


// CMy3DLogicViewerDlg 메시지 처리기

BOOL CMy3DLogicViewerDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 시스템 메뉴에 "정보..." 메뉴 항목을 추가합니다.

	// IDM_ABOUTBOX는 시스템 명령 범위에 있어야 합니다.
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != nullptr)
	{
		BOOL bNameValid;
		CString strAboutMenu;
		bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
		ASSERT(bNameValid);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// 이 대화 상자의 아이콘을 설정합니다.  응용 프로그램의 주 창이 대화 상자가 아닐 경우에는
	//  프레임워크가 이 작업을 자동으로 수행합니다.
	SetIcon(m_hIcon, TRUE);			// 큰 아이콘을 설정합니다.
	SetIcon(m_hIcon, FALSE);		// 작은 아이콘을 설정합니다.

	// OpenGL 초기화
	InitializeOpenGL();
	
	// 레이어 리스트 초기화
	InitializeLayerList();

	// 렌더링 타이머 시작 (30 FPS)
	m_nTimerID = SetTimer(1, 33, NULL);

	return TRUE;  // 포커스를 컨트롤에 설정하지 않으면 TRUE를 반환합니다.
}

void CMy3DLogicViewerDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialogEx::OnSysCommand(nID, lParam);
	}
}

// 대화 상자에 최소화 단추를 추가할 경우 아이콘을 그리려면
//  아래 코드가 필요합니다.  문서/뷰 모델을 사용하는 MFC 애플리케이션의 경우에는
//  프레임워크에서 이 작업을 자동으로 수행합니다.

void CMy3DLogicViewerDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // 그리기를 위한 디바이스 컨텍스트입니다.

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// 클라이언트 사각형에서 아이콘을 가운데에 맞춥니다.
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// 아이콘을 그립니다.
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}

// 사용자가 최소화된 창을 끄는 동안에 커서가 표시되도록 시스템에서
//  이 함수를 호출합니다.
HCURSOR CMy3DLogicViewerDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

void CMy3DLogicViewerDlg::InitializeOpenGL()
{
	// Picture Control 찾기 (리소스 에디터에서 IDC_PICTURE_OPENGL로 추가해야 함)
	m_pPictureControl = GetDlgItem(IDC_PICTURE_OPENGL);
	
	if (m_pPictureControl != nullptr)
	{
		CRect rect;
		m_pPictureControl->GetClientRect(&rect);
		HWND hWnd = m_pPictureControl->GetSafeHwnd();
		
		if (!m_glControl.InitOpenGL(hWnd, rect))
		{
			AfxMessageBox(_T("OpenGL 초기화 실패!"));
		}
	}
	else
	{
		AfxMessageBox(_T("Picture Control을 찾을 수 없습니다. 리소스에서 IDC_PICTURE_OPENGL ID로 Picture Control을 추가하세요."));
	}
}

void CMy3DLogicViewerDlg::InitializeLayerList()
{
	// 레이어 리스트 컨트롤이 있는지 확인
	if (m_layerListCtrl.GetSafeHwnd() == NULL)
		return;

	// 리스트 컨트롤 스타일 설정
	m_layerListCtrl.SetExtendedStyle(
		LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

	// 컬럼 추가
	m_layerListCtrl.InsertColumn(0, _T("레이어"), LVCFMT_LEFT, 100);
	m_layerListCtrl.InsertColumn(1, _T("타입"), LVCFMT_LEFT, 80);
	m_layerListCtrl.InsertColumn(2, _T("정점"), LVCFMT_RIGHT, 60);
}

void CMy3DLogicViewerDlg::UpdateLayerList()
{
	m_layerListCtrl.DeleteAllItems();

	int layerCount = m_glControl.GetLayerCount();
	
	for (int i = 0; i < layerCount; i++)
	{
		std::string layerName = m_glControl.GetLayerName(i);
		CString name(layerName.c_str());
		
		int index = m_layerListCtrl.InsertItem(i, name);
		m_layerListCtrl.SetItemText(index, 1, _T("Signal")); // 타입 (추후 확장 가능)
		m_layerListCtrl.SetItemText(index, 2, _T("-")); // 정점 수 (추후 확장 가능)
		
		// 기본적으로 모든 레이어 체크
		m_layerListCtrl.SetCheck(index, m_glControl.IsLayerVisible(i) ? TRUE : FALSE);
	}
}

void CMy3DLogicViewerDlg::UpdateLayerColors()
{
	// 레이어별로 다른 색상 할당 (추후 구현)
}

void CMy3DLogicViewerDlg::LoadAndDisplayODB(const CString& path)
{
	CString debugMsg;
	debugMsg.Format(_T("선택한 경로: %s\n\n"), path);

	// ODB++ 로드 시도
	BOOL loadResult = m_odbLoader.LoadODBDirectory(path);
	
	// 로드 결과 메시지 추가
	if (!loadResult)
	{
		CString errMsg = m_odbLoader.GetLastError();
		if (!errMsg.IsEmpty())
		{
			debugMsg += _T("상태: ") + errMsg + _T("\n\n");
		}
		else
		{
			debugMsg += _T("상태: 알 수 없는 오류 발생\n\n");
		}
	}
	else
	{
		debugMsg += _T("상태: 로드 성공\n\n");
	}

	// Steps 정보
	const auto& steps = m_odbLoader.GetSteps();
	
	if (!steps.empty())
	{
		// 레이어별 데이터 생성
		std::vector<LayerData> layers;
		
		// 기본 색상 팔레트
		float colors[][3] = {
			{0.0f, 0.7f, 0.0f},  // 초록 (Top)
			{0.0f, 0.0f, 0.7f},  // 파랑 (Bottom)
			{0.7f, 0.0f, 0.0f},  // 빨강 (Power)
			{0.7f, 0.7f, 0.0f},  // 노랑 (GND)
			{0.7f, 0.0f, 0.7f},  // 자주 (Signal)
			{0.0f, 0.7f, 0.7f} // 청록 (Etc)
		};
		int colorCount = sizeof(colors) / sizeof(colors[0]);
		
		int colorIndex = 0;
		for (const auto& layer : steps[0].layers)
		{
			LayerData layerData;
			layerData.name = layer.name;
			layerData.vertices = layer.vertices;
			layerData.indices = layer.indices;
			layerData.visible = true;
			
			// 색상 할당
			layerData.color[0] = colors[colorIndex % colorCount][0];
			layerData.color[1] = colors[colorIndex % colorCount][1];
			layerData.color[2] = colors[colorIndex % colorCount][2];
			
			layers.push_back(layerData);
			colorIndex++;
		}
		
		// OpenGL 컨트롤에 레이어 데이터 설정
		m_glControl.SetODBLayers(layers);
		
		// 레이어 리스트 업데이트
		UpdateLayerList();
		
		debugMsg.AppendFormat(_T("Step 개수: %d\n"), steps.size());
		debugMsg.AppendFormat(_T("레이어 개수: %d\n"), steps[0].layers.size());
		
		int totalVertices = 0;
		int totalTriangles = 0;
		for (const auto& layer : steps[0].layers)
		{
			totalVertices += layer.vertices.size() / 3;
			totalTriangles += layer.indices.size() / 3;
		}
		
		debugMsg.AppendFormat(_T("총 정점 개수: %d\n"), totalVertices);
		debugMsg.AppendFormat(_T("총 삼각형 개수: %d\n\n"), totalTriangles);
		debugMsg += _T("✓ 3D 뷰에 지오메트리가 표시됩니다.\n");
		debugMsg += _T("✓ 레이어 리스트에서 체크박스로 ON/OFF 가능\n");
		debugMsg += _T("\n조작법:\n");
		debugMsg += _T("- 마우스 좌클릭 + 드래그: 회전\n");
		debugMsg += _T("- 마우스 휠: 줌 인/아웃\n");
		debugMsg += _T("- 레이어 체크박스: 표시/숨김");
		
		AfxMessageBox(debugMsg);
	}
	else
	{
		debugMsg += _T("✗ 지오메트리 데이터를 가져올 수 없습니다.\n");
		debugMsg += _T("\n가능한 원인:\n");
		debugMsg += _T("- 선택한 디렉토리가 비어있음\n");
		debugMsg += _T("- ODB++ 형식이 아님\n");
		debugMsg += _T("- 파싱 오류 발생");
		
		AfxMessageBox(debugMsg);
	}
}

void CMy3DLogicViewerDlg::OnBnClickedButtonLoadOdbp()
{
	// 폴더 선택 대화상자
	BROWSEINFO bi = { 0 };
	bi.hwndOwner = m_hWnd;
	bi.lpszTitle = _T("ODB++ 디렉토리를 선택하세요 (또는 아무 폴더나 선택하여 샘플 보기)");
	bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
	
	LPITEMIDLIST pidl = SHBrowseForFolder(&bi);
	
	if (pidl != NULL)
	{
		TCHAR path[MAX_PATH];
		if (SHGetPathFromIDList(pidl, path))
		{
			// 디렉토리 분석 표시 (디버그 모드)
			#ifdef _DEBUG
			CString analysis = CODBLoaderDebug::AnalyzeDirectory(path);
			int result = MessageBox(analysis + _T("\n\n이 디렉토리를 로드하시겠습니까?"), 
				_T("디렉토리 분석"), MB_YESNO | MB_ICONINFORMATION);
			
			if (result != IDYES)
			{
				CoTaskMemFree(pidl);
				return;
			}
			#endif
			
			LoadAndDisplayODB(path);
		}
		
		CoTaskMemFree(pidl);
	}
}

void CMy3DLogicViewerDlg::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent == m_nTimerID)
	{
		// OpenGL 렌더링
		m_glControl.Render();
	}

	CDialogEx::OnTimer(nIDEvent);
}

void CMy3DLogicViewerDlg::OnDestroy()
{
	CDialogEx::OnDestroy();

	// 타이머 중지
	if (m_nTimerID != 0)
	{
		KillTimer(m_nTimerID);
		m_nTimerID = 0;
	}

	// OpenGL 정리
	m_glControl.CleanupOpenGL();
}

void CMy3DLogicViewerDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialogEx::OnSize(nType, cx, cy);

	// Picture Control 크기 변경 시 OpenGL 뷰포트도 업데이트
	if (m_pPictureControl != nullptr && m_pPictureControl->GetSafeHwnd() != NULL)
	{
		CRect rect;
		m_pPictureControl->GetClientRect(&rect);
		m_glControl.Resize(rect.Width(), rect.Height());
	}
}

void CMy3DLogicViewerDlg::OnLButtonDown(UINT nFlags, CPoint point)
{
	// Picture Control 영역 내에서만 드래그 시작
	if (m_pPictureControl != nullptr)
	{
		CRect rect;
		m_pPictureControl->GetWindowRect(&rect);
		ScreenToClient(&rect);
		
		if (rect.PtInRect(point))
		{
			m_bMouseDragging = TRUE;
			m_lastMousePos = point;
			SetCapture();
		}
	}

	CDialogEx::OnLButtonDown(nFlags, point);
}

void CMy3DLogicViewerDlg::OnLButtonUp(UINT nFlags, CPoint point)
{
	if (m_bMouseDragging)
	{
		m_bMouseDragging = FALSE;
		ReleaseCapture();
	}

	CDialogEx::OnLButtonUp(nFlags, point);
}

void CMy3DLogicViewerDlg::OnMouseMove(UINT nFlags, CPoint point)
{
	if (m_bMouseDragging)
	{
		// 마우스 이동량 계산
		int deltaX = point.x - m_lastMousePos.x;
		int deltaY = point.y - m_lastMousePos.y;
		
		// 회전 업데이트
		m_rotationY += deltaX * 0.5f;
		m_rotationX += deltaY * 0.5f;
		
		// OpenGL 컨트롤에 회전 적용
		m_glControl.SetRotation(m_rotationX, m_rotationY, 0.0f);
		
		m_lastMousePos = point;
	}

	CDialogEx::OnMouseMove(nFlags, point);
}

BOOL CMy3DLogicViewerDlg::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
	// 줌 업데이트
	m_zoomFactor += zDelta / 1200.0f;
	
	if (m_zoomFactor < 0.1f)
		m_zoomFactor = 0.1f;
	if (m_zoomFactor > 10.0f)
		m_zoomFactor = 10.0f;
	
	m_glControl.SetZoom(m_zoomFactor);

	return CDialogEx::OnMouseWheel(nFlags, zDelta, pt);
}

void CMy3DLogicViewerDlg::OnLvnItemchangedListLayers(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMLISTVIEW pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	
	// 체크박스 상태 변경 확인
	if ((pNMLV->uChanged & LVIF_STATE) && 
		((pNMLV->uNewState & LVIS_STATEIMAGEMASK) != (pNMLV->uOldState & LVIS_STATEIMAGEMASK)))
	{
		int item = pNMLV->iItem;
		BOOL checked = m_layerListCtrl.GetCheck(item);
		
		// OpenGL 컨트롤에 레이어 표시/숨김 설정
		m_glControl.SetLayerVisible(item, checked ? true : false);
	}
	
	*pResult = 0;
}

void CMy3DLogicViewerDlg::OnBnClickedButtonShowAll()
{
	// 모든 레이어 표시
	int count = m_layerListCtrl.GetItemCount();
	for (int i = 0; i < count; i++)
	{
		m_layerListCtrl.SetCheck(i, TRUE);
		m_glControl.SetLayerVisible(i, true);
	}
}

void CMy3DLogicViewerDlg::OnBnClickedButtonHideAll()
{
	// 모든 레이어 숨김
	int count = m_layerListCtrl.GetItemCount();
	for (int i = 0; i < count; i++)
	{
		m_layerListCtrl.SetCheck(i, FALSE);
		m_glControl.SetLayerVisible(i, false);
	}
}
