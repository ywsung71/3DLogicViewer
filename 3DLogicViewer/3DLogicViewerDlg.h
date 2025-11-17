// 3DLogicViewerDlg.h: 헤더 파일
//

#pragma once

#include "OpenGLControl.h"
#include "ODBLoader.h"
#include "afxcmn.h" // CListCtrl 사용을 위한 헤더

// CMy3DLogicViewerDlg 대화 상자
class CMy3DLogicViewerDlg : public CDialogEx
{
// 생성입니다.
public:
	CMy3DLogicViewerDlg(CWnd* pParent = nullptr);	// 표준 생성자입니다.

// 대화 상자 데이터입니다.
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_MY3DLOGICVIEWER_DIALOG };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV 지원입니다.


// 구현입니다.
protected:
	HICON m_hIcon;

	// 생성된 메시지 맵 함수
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()

private:
	// OpenGL 컨트롤
	COpenGLControl m_glControl;
	
	// ODB++ 로더
	CODBLoader m_odbLoader;
	CODBLoader* m_pLoadedODBLoader;  // 로딩 완료된 로더
	
	// Picture Control 윈도우
	CWnd* m_pPictureControl;
	
	// 레이어 리스트 컨트롤
	CListCtrl m_layerListCtrl;
	
	// 타이머 ID
	UINT_PTR m_nTimerID;
	
	// 마우스 상태
	BOOL m_bMouseDragging;
	CPoint m_lastMousePos;
	float m_rotationX;
	float m_rotationY;
	float m_zoomFactor;
	
	// 초기화 함수
	void InitializeOpenGL();
	void InitializeLayerList();
	void LoadAndDisplayODB(const CString& path);
	void LoadAndDisplayODBWithProgress(const CString& path);  // 프로그레스 포함 로딩
	void UpdateLayerList();
	void UpdateLayerColors();

public:
	afx_msg void OnBnClickedButtonLoadOdbp();
	afx_msg void OnTimer(UINT_PTR nIDEvent);
	afx_msg void OnDestroy();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
	afx_msg void OnLvnItemchangedListLayers(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnBnClickedButtonShowAll();
	afx_msg void OnBnClickedButtonHideAll();
};
