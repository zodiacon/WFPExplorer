#include "pch.h"
#include "CalloutDrivers.h"
#include "StringHelper.h"

#pragma comment(lib, "tdh")
#pragma comment(lib, "version")

namespace {
	// Microsoft.Windows.Networking.WFP.Callout (netio.sys)
	GUID const WfpCalloutProvider = { 0x00e7ee66, 0x5b24, 0x5c41, { 0x22, 0xcb, 0xaf, 0x98, 0xf6, 0x3e, 0x2f, 0x90 } };
	// its keyword for the callout events (netio traces the rundown only at a level above warning)
	ULONGLONG const CalloutKeyword = 0x2;
	PCWSTR const SessionName = L"WFPExplorer Callout Drivers";

	struct TraceProperties {
		EVENT_TRACE_PROPERTIES Properties;
		WCHAR LogFileName[MAX_PATH];
		WCHAR SessionName[64];

		explicit TraceProperties(PCWSTR logFile = nullptr) {
			memset(this, 0, sizeof(*this));
			Properties.Wnode.BufferSize = sizeof(*this);
			Properties.Wnode.Flags = WNODE_FLAG_TRACED_GUID;
			Properties.Wnode.ClientContext = 1;	// QPC time stamps
			Properties.LogFileMode = EVENT_TRACE_FILE_MODE_SEQUENTIAL;
			Properties.LoggerNameOffset = offsetof(TraceProperties, SessionName);
			Properties.LogFileNameOffset = offsetof(TraceProperties, LogFileName);
			if (logFile)
				wcscpy_s(LogFileName, logFile);
		}
	};

	//
	// an event's top level properties as text, by name (TDH decodes TraceLogging events from their own metadata)
	//
	std::unordered_map<std::wstring, std::wstring> GetEventProperties(PEVENT_RECORD rec) {
		std::unordered_map<std::wstring, std::wstring> props;
		ULONG size = 0;
		if (::TdhGetEventInformation(rec, 0, nullptr, nullptr, &size) != ERROR_INSUFFICIENT_BUFFER)
			return props;
		auto buffer = std::make_unique<BYTE[]>(size);
		auto info = reinterpret_cast<PTRACE_EVENT_INFO>(buffer.get());
		if (::TdhGetEventInformation(rec, 0, nullptr, info, &size) != ERROR_SUCCESS)
			return props;

		auto data = static_cast<PBYTE>(rec->UserData);
		USHORT left = rec->UserDataLength;
		ULONG pointerSize = (rec->EventHeader.Flags & EVENT_HEADER_FLAG_32_BIT_HEADER) ? 4 : 8;
		for (ULONG i = 0; i < info->TopLevelPropertyCount; i++) {
			auto& prop = info->EventPropertyInfoArray[i];
			// simple values only: the ones after a structure or an array can't be found without decoding it
			if ((prop.Flags & (PropertyStruct | PropertyParamCount | PropertyParamLength)) || prop.count != 1)
				break;
			WCHAR text[512];
			ULONG textSize = sizeof(text);
			USHORT consumed = 0;
			if (::TdhFormatProperty(info, nullptr, pointerSize, prop.nonStructType.InType, prop.nonStructType.OutType,
				prop.length, left, data, &textSize, text, &consumed) != ERROR_SUCCESS)
				break;
			props[reinterpret_cast<PCWSTR>(buffer.get() + prop.NameOffset)] = text;
			data += consumed;
			left -= consumed;
		}
		return props;
	}

	void WINAPI OnEvent(PEVENT_RECORD rec) {
		if (rec->EventHeader.ProviderId != WfpCalloutProvider)
			return;
		auto props = GetEventProperties(rec);
		auto id = props.find(L"CalloutId");
		auto name = props.find(L"DriverName");
		if (id == props.end() || name == props.end() || name->second.empty())
			return;
		auto drivers = static_cast<std::unordered_map<UINT32, CString>*>(rec->UserContext);
		(*drivers)[(UINT32)wcstoul(id->second.c_str(), nullptr, 0)] = name->second.c_str();
	}

	//
	// the drivers' names, by callout ID: a session writes netio's rundown to a temporary file, which is read once
	// the session has stopped (a real time consumer could miss events traced before it connects)
	//
	std::unordered_map<UINT32, CString> QueryDriverNames() {
		std::unordered_map<UINT32, CString> names;
		WCHAR dir[MAX_PATH], path[MAX_PATH];
		if (!::GetTempPath(_countof(dir), dir) || !::GetTempFileName(dir, L"wfp", 0, path))
			return names;

		// a session that an instance couldn't stop (e.g. it was killed)
		TraceProperties props;
		::ControlTrace(0, SessionName, &props.Properties, EVENT_TRACE_CONTROL_STOP);

		props = TraceProperties(path);
		TRACEHANDLE session;
		if (::StartTrace(&session, SessionName, &props.Properties) == ERROR_SUCCESS) {
			// netio traces the rundown when the provider is enabled
			::EnableTraceEx2(session, &WfpCalloutProvider, EVENT_CONTROL_CODE_ENABLE_PROVIDER, TRACE_LEVEL_VERBOSE,
				CalloutKeyword, 0, 0, nullptr);
			props = TraceProperties();
			::ControlTrace(session, nullptr, &props.Properties, EVENT_TRACE_CONTROL_STOP);

			EVENT_TRACE_LOGFILE log{};
			log.LogFileName = path;
			log.ProcessTraceMode = PROCESS_TRACE_MODE_EVENT_RECORD;
			log.EventRecordCallback = OnEvent;
			log.Context = &names;
			if (auto trace = ::OpenTrace(&log); trace != INVALID_PROCESSTRACE_HANDLE) {
				::ProcessTrace(&trace, 1, nullptr, nullptr);
				::CloseTrace(trace);
			}
		}
		::DeleteFile(path);
		return names;
	}

	CString GetVersionString(BYTE const* data, WORD language, WORD codePage, PCWSTR name) {
		PWSTR value;
		UINT size;
		if (::VerQueryValue(data, std::format(L"\\StringFileInfo\\{:04x}{:04x}\\{}", language, codePage, name).c_str(),
			(void**)&value, &size) && size > 0)
			return value;
		return L"";
	}

	void ReadVersionInfo(CalloutDriver& driver) {
		DWORD handle;
		auto size = ::GetFileVersionInfoSize(driver.ImagePath, &handle);
		if (size == 0)
			return;
		auto data = std::make_unique<BYTE[]>(size);
		if (!::GetFileVersionInfo(driver.ImagePath, 0, size, data.get()))
			return;
		struct Translation {
			WORD Language, CodePage;
		} *translation;
		UINT len;
		if (!::VerQueryValue(data.get(), L"\\VarFileInfo\\Translation", (void**)&translation, &len) || len < sizeof(Translation))
			return;
		driver.Description = GetVersionString(data.get(), translation->Language, translation->CodePage, L"FileDescription");
		driver.Company = GetVersionString(data.get(), translation->Language, translation->CodePage, L"CompanyName");

		// the numeric version (the FileVersion string can have more, e.g. a build's commit hash)
		VS_FIXEDFILEINFO* fixed;
		if (::VerQueryValue(data.get(), L"\\", (void**)&fixed, &len) && len >= sizeof(*fixed))
			driver.Version = std::format(L"{}.{}.{}.{}", HIWORD(fixed->dwFileVersionMS), LOWORD(fixed->dwFileVersionMS),
				HIWORD(fixed->dwFileVersionLS), LOWORD(fixed->dwFileVersionLS)).c_str();
	}

	//
	// a service's ImagePath as a file path: it can be relative to the Windows directory ("System32\drivers\x.sys",
	// "\SystemRoot\..."), an NT path ("\??\C:\..."), or missing (the default: System32\drivers\<service>.sys)
	//
	CString ImagePathToFile(CString path, CString const& serviceName) {
		if (path.IsEmpty())
			path = L"%SystemRoot%\\System32\\drivers\\" + serviceName + L".sys";
		else if (path.Left(12).CompareNoCase(L"\\SystemRoot\\") == 0)
			path = L"%SystemRoot%\\" + path.Mid(12);
		else if (path.Left(4) == L"\\??\\")
			path = path.Mid(4);
		else if (path.GetLength() > 1 && path[0] != L'\\' && path[1] != L':' && path[0] != L'%')
			path = L"%SystemRoot%\\" + path;

		WCHAR expanded[MAX_PATH];
		return ::ExpandEnvironmentStrings(path, expanded, _countof(expanded)) ? CString(expanded) : path;
	}
}

std::unordered_map<UINT32, CalloutDriver const*> CalloutDrivers::Query() {
	std::unordered_map<UINT32, CalloutDriver const*> drivers;
	for (auto& [id, name] : QueryDriverNames())
		drivers[id] = GetDriver(name);
	return drivers;
}

CalloutDriver const* CalloutDrivers::GetDriver(CString const& driverName) {
	static std::unordered_map<std::wstring, std::unique_ptr<CalloutDriver>> drivers;
	auto& driver = drivers[(PCWSTR)driverName];
	if (driver)
		return driver.get();

	driver = std::make_unique<CalloutDriver>();
	driver->Name = driverName;
	// a driver object is named after the driver's service (\Driver\<service>)
	driver->ServiceName = driverName.Mid(driverName.ReverseFind(L'\\') + 1);
	CRegKey key;
	if (key.Open(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Services\\" + driver->ServiceName, KEY_READ) == ERROR_SUCCESS) {
		WCHAR path[MAX_PATH];
		ULONG len = _countof(path);
		driver->ImagePath = ImagePathToFile(key.QueryStringValue(L"ImagePath", path, &len) == ERROR_SUCCESS ? path : L"",
			driver->ServiceName);
		ReadVersionInfo(*driver);
		if (driver->Description.IsEmpty()) {
			len = _countof(path);
			if (key.QueryStringValue(L"DisplayName", path, &len) == ERROR_SUCCESS)
				driver->Description = StringHelper::ParseMUIString(path);
		}
	}
	return driver.get();
}
