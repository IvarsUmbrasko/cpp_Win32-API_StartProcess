#undef UNICODE
#include <windows.h>
#include <stdio.h>
#include "resource.h"

#pragma warning(disable : 4996)
HANDLE procHandle;
DWORD exitCode;
BOOL CALLBACK MainWndProc(HWND, UINT, WPARAM, LPARAM);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int) {
	DialogBox(hInstance, MAKEINTRESOURCE(IDD_MAINDIALOG), NULL, DLGPROC(MainWndProc));
	return 0;
}

bool BrowseFileName(HWND Wnd, char* FileName) {
	OPENFILENAME ofn = { 0 };
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = Wnd;
	ofn.lpstrFilter = ("All\0*.*\0");
	ofn.lpstrFile = FileName;
	ofn.nMaxFile = MAX_PATH;
	ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
	ofn.lpstrDefExt = "exe";

	return GetOpenFileName(&ofn);
}


void startProcess(HWND wnd) {
	char buf[100];
	GetDlgItemText(wnd, IDC_COMMANDLINE, buf, 100);
	STARTUPINFO si;
	ZeroMemory(&si, sizeof(si));
	si.cb = sizeof(si);

	PROCESS_INFORMATION pi;
	ZeroMemory(&pi, sizeof(pi));

	if (CreateProcess(NULL, buf, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
		if (procHandle != NULL) {
			CloseHandle(procHandle);
		}
		procHandle = pi.hProcess;
		SetDlgItemText(wnd, IDC_STATE, "Running");
		SetDlgItemInt(wnd, IDC_PID, pi.dwProcessId, TRUE);
		SetDlgItemText(wnd, IDC_FINISHTIME, "");
		EnableWindow(GetDlgItem(wnd, IDC_START), FALSE);
		CloseHandle(pi.hThread);
	}
}

void setTime(HWND wnd, int whatToSet) {
	char buf[100];
	FILETIME startTime, endTime, kernel, user, convTime;
	SYSTEMTIME sysTime;
	if (whatToSet == 1 && GetProcessTimes(procHandle, &startTime, &endTime, &kernel, &user)) {
		FileTimeToLocalFileTime(&endTime, &convTime);
		FileTimeToSystemTime(&convTime, &sysTime);
		sprintf_s(buf, "%02d:%02d:%02d", sysTime.wHour, sysTime.wMinute, sysTime.wSecond);
		SetDlgItemText(wnd, IDC_FINISHTIME, buf);

	}
	else {
		if (GetProcessTimes(procHandle, &startTime, &endTime, &kernel, &user)) {
			FileTimeToLocalFileTime(&startTime, &convTime);
			FileTimeToSystemTime(&convTime, &sysTime);
			sprintf_s(buf, "%02d:%02d:%02d", sysTime.wHour, sysTime.wMinute, sysTime.wSecond);
			SetDlgItemText(wnd, IDC_STARTTIME, buf);
		}
	}
}

void terminateProcess(HWND wnd) {
	char buf[100];
	FILETIME startTime, endTime, kernel, user, convStartTime;
	SYSTEMTIME sysTime;
	if (procHandle != NULL) {
		if (GetExitCodeProcess(procHandle, &exitCode)) {
			if (TerminateProcess(procHandle, exitCode)) {
				WaitForSingleObject(procHandle, INFINITE);
				setTime(wnd, 1);
				CloseHandle(procHandle);
				procHandle = NULL;
				EnableWindow(GetDlgItem(wnd, IDC_TERMINATE), FALSE);
				EnableWindow(GetDlgItem(wnd, IDC_START), TRUE);
				SetDlgItemText(wnd, IDC_STATE, "Finished");
			}
		}
	}
}

void checkStatuss(HWND wnd) {
	if (procHandle != NULL) {
		if (GetExitCodeProcess(procHandle, &exitCode)) {
			if (exitCode == 0) {
				SetDlgItemText(wnd, IDC_STATE, "Finished");
				EnableWindow(GetDlgItem(wnd, IDC_TERMINATE), FALSE);
				EnableWindow(GetDlgItem(wnd, IDC_START), TRUE);
				setTime(wnd, 1);
				CloseHandle(procHandle);
				procHandle = NULL;
			}
			else {
				setTime(wnd, 2);
				EnableWindow(GetDlgItem(wnd, IDC_TERMINATE), TRUE);
				EnableWindow(GetDlgItem(wnd, IDC_START), FALSE);
			}
		}
	}
}

BOOL CALLBACK MainWndProc(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) {
	switch (Msg) {
	case WM_INITDIALOG:
		EnableWindow(GetDlgItem(hWnd, IDC_TERMINATE), FALSE);
		{
			char filename[MAX_PATH] = "notepad.exe";
			SetDlgItemText(hWnd, IDC_COMMANDLINE, filename);
		}
		SetTimer(hWnd, NULL, 200, NULL);
		return TRUE;
	case WM_TIMER:
		checkStatuss(hWnd);
		return TRUE;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDC_START:
			startProcess(hWnd);
			return TRUE;
		case IDC_BROWSE:
		{
			char filename[MAX_PATH] = "";
			if (BrowseFileName(hWnd, filename))
			{
				SetDlgItemText(hWnd, IDC_COMMANDLINE, filename);
			}
		}
		return TRUE;
		case IDC_TERMINATE:
			terminateProcess(hWnd);
			return TRUE;
		case IDOK:
			DestroyWindow(hWnd);
			return TRUE;
		}
		return FALSE;
	case WM_DESTROY:
		PostQuitMessage(0);
		return TRUE;
	}
	return FALSE;
}