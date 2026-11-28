#include <windows.h>
#include <winhttp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "util.h"
#include "version.h"
#pragma comment(lib, "winhttp.lib")

// HTTP/HTTPS file download on its own thread, one at a time, for server downloads (cl_net.cpp). The data
// goes to a ".www" file of its own next to the target, which only appears when the whole file is there.
// Win32 only, no game calls, so tests/unit_test.cpp can link it.

struct Job {
	volatile LONG refs; // the thread and the owner
	volatile LONG status, received, cancel;
	wchar_t url[1024];
	char target[MAX_PATH], part[MAX_PATH + 16];
	int expected; // bytes, 0 if unknown
	const char* error;
};

static Job* current;

static void Job_Release(Job* job) {
	if (!InterlockedDecrement(&job->refs))
		free(job);
}

static const char* Download_Receive(HINTERNET req, Job* job) {
	DWORD status = 0, size = sizeof(status);
	if (!WinHttpSendRequest(req, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)
		|| !WinHttpReceiveResponse(req, NULL) // follows redirects, http to https too (never https to http)
		|| !WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, NULL, &status, &size, NULL))
		return "can't connect";
	if (status != 200)
		return "the web server does not have the file";

	// the declared size, checked at the end; missing for chunked answers
	DWORD length = 0;
	size = sizeof(length);
	if (!WinHttpQueryHeaders(req, WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER, NULL, &length, &size, NULL))
		length = 0;

	const int maxSize = 1 << 30;
	char* buf = (char*)malloc(65536);
	FILE* f = buf ? fopen(job->part, "wb") : NULL;
	const char* error = f ? NULL : "can't write the file";
	while (!error) {
		DWORD read = 0;
		if (job->cancel)
			error = "cancelled";
		else if (!WinHttpReadData(req, buf, 65536, &read))
			error = "connection lost";
		else if (!read)
			break;
		else if (!job->received && (read < 2 || buf[0] != 'P' || buf[1] != 'K'))
			error = "not a pk3 file"; // e.g. an error page
		else if ((int)read > maxSize - job->received)
			error = "file too big";
		else if (fwrite(buf, 1, read, f) != read)
			error = "can't write the file";
		else
			InterlockedExchangeAdd(&job->received, read);
	}
	if (f && fclose(f) && !error)
		error = "can't write the file";
	free(buf);
	if (!error && (!job->received || (length && (DWORD)job->received != length) || (job->expected > 0 && job->received != job->expected)))
		error = "wrong size";
	return error;
}

static DWORD WINAPI Download_Thread(LPVOID param) {
	Job* job = (Job*)param;
	wchar_t host[256], path[1024];
	URL_COMPONENTS uc = { sizeof(uc) };
	uc.lpszHostName = host;
	uc.dwHostNameLength = 256;
	uc.lpszUrlPath = path; // with the query
	uc.dwUrlPathLength = 1024;

	const char* error = "bad address";
	if (WinHttpCrackUrl(job->url, 0, 0, &uc)) {
		error = "can't connect";
		HINTERNET session = WinHttpOpen(L"CoD-1.5x/" BUILD, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
		HINTERNET conn = session ? WinHttpConnect(session, host, uc.nPort, 0) : NULL;
		HINTERNET req = conn ? WinHttpOpenRequest(conn, L"GET", path, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
			uc.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0) : NULL;
		if (req) {
			// the address comes from the game server: never answer with the Windows login, don't keep cookies
			DWORD logon = WINHTTP_AUTOLOGON_SECURITY_LEVEL_HIGH, off = WINHTTP_DISABLE_COOKIES | WINHTTP_DISABLE_AUTHENTICATION;
			WinHttpSetTimeouts(req, 5000, 5000, 10000, 10000);
			if (WinHttpSetOption(req, WINHTTP_OPTION_AUTOLOGON_POLICY, &logon, sizeof(logon))
				&& WinHttpSetOption(req, WINHTTP_OPTION_DISABLE_FEATURE, &off, sizeof(off)))
				error = Download_Receive(req, job);
		}
		if (req) WinHttpCloseHandle(req);
		if (conn) WinHttpCloseHandle(conn);
		if (session) WinHttpCloseHandle(session);
	}

	if (error || job->cancel)
		DeleteFileA(job->part);
	job->error = error;
	InterlockedExchange(&job->status, error ? DOWNLOAD_FAILED : DOWNLOAD_DONE);
	if (job->cancel) // cancelled just now
		DeleteFileA(job->part);
	Job_Release(job);
	return 0;
}

// false if the address is not http/https or the download can't start. A running one is cancelled.
bool Download_Start(const char* url, const char* target, int expected) {
	Download_Cancel();
	if (!url || !target || (_strnicmp(url, "http://", 7) && _strnicmp(url, "https://", 8)) || strlen(target) >= MAX_PATH)
		return false;
	Job* job = (Job*)calloc(1, sizeof(Job));
	if (!job || !MultiByteToWideChar(CP_UTF8, 0, url, -1, job->url, 1024)) {
		free(job);
		return false;
	}
	strcpy(job->target, target);
	_snprintf(job->part, sizeof(job->part), "%s.%08lx.www", target, GetTickCount());
	job->part[sizeof(job->part) - 1] = 0;
	job->expected = expected;
	job->refs = 2;

	char dir[MAX_PATH]; // the mod folder may not exist yet
	strcpy(dir, target);
	char* slash = strrchr(dir, '\\'), *slash2 = strrchr(dir, '/');
	if (slash2 > slash) slash = slash2;
	if (slash) {
		*slash = 0;
		CreateDirectoryA(dir, NULL);
	}

	HANDLE thread = CreateThread(NULL, 0, Download_Thread, job, 0, NULL);
	if (!thread) {
		free(job);
		return false;
	}
	CloseHandle(thread);
	current = job;
	return true;
}

// DOWNLOAD_*; DONE and FAILED (with the reason) are returned once, then IDLE
int Download_Status(int* received, const char** error) {
	Job* job = current;
	if (!job)
		return DOWNLOAD_IDLE;
	*received = job->received;
	int status = InterlockedCompareExchange(&job->status, 0, 0);
	if (status == DOWNLOAD_RUNNING)
		return status;
	*error = job->error;
	if (status == DOWNLOAD_DONE && !MoveFileExA(job->part, job->target, MOVEFILE_REPLACE_EXISTING)) {
		DeleteFileA(job->part);
		*error = "can't write the file";
		status = DOWNLOAD_FAILED;
	}
	current = NULL;
	Job_Release(job);
	return status;
}

void Download_Cancel() {
	Job* job = current;
	if (!job)
		return;
	current = NULL;
	InterlockedExchange(&job->cancel, 1);
	if (InterlockedCompareExchange(&job->status, 0, 0) != DOWNLOAD_RUNNING)
		DeleteFileA(job->part); // finished before it saw the cancel
	Job_Release(job);
}
