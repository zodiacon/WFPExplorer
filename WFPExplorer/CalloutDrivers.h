#pragma once

//
// the driver that registered a callout (FwpsCalloutRegister), and its file
//
struct CalloutDriver {
	CString Name;			// the driver object's name, e.g. \Driver\WdNisDrv
	CString ServiceName;	// e.g. WdNisDrv
	CString ImagePath;		// the driver's file, from its service key
	CString Description;	// from the file's version information
	CString Company;
	CString Version;
};

//
// The user-mode WFP API doesn't say which driver registered a callout; netio.sys does, in an undocumented ETW
// TraceLogging provider (Microsoft.Windows.Networking.WFP.Callout): enabling it makes netio trace each callout a driver
// registered (a "rundown"), with its callout ID and its driver object's name. Built-in callouts aren't traced, and
// the ones registered without a device object come without a name.
// The trace needs administrator rights (which WFP Explorer has). If it fails, or a later Windows changes the provider,
// there are no drivers to show
//
struct CalloutDrivers abstract final {
	// the drivers of the registered callouts, by callout ID (a short ETW session)
	static std::unordered_map<UINT32, CalloutDriver const*> Query();
	// a driver's service and file, by its driver object's name (cached for the life of the process)
	static CalloutDriver const* GetDriver(CString const& driverName);
};
