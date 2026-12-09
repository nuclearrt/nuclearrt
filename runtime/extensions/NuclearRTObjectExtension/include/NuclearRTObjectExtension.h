#pragma once

#include "Extension.h"
#include "ObjectInstance.h"

class NuclearRTObjectExtension : public Extension {
public:
	NuclearRTObjectExtension(unsigned int objectInfoHandle, int type, std::string name)
		: Extension(objectInfoHandle, type, name) {}

	// Conditions
	bool IsRunningOnNuclearRT() { return true; }
	bool IsDebugBuild();
	bool IsRunningOnWindows();
	bool IsRunningOnMac();
	bool IsRunningOnLinux();
	bool IsRunningOnWeb();
	bool IsRunningOnAndroid() { return false; }
	bool IsRunningOniOS();
	bool IsRunningOnSwitch();

	CValue GetRuntimeName() { return CValue("NuclearRT"); }
	CValue NotAvailable() { return CValue("N/A"); }
};
