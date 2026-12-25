#pragma once

// BitComet eMule plugin host IPC. BitComet 2.23 talks to plugin_eMule.exe through
// a named shared-memory RPC channel, two events, a mutex, and a message sink window.

namespace BitCometPluginIpc
{
	void Start();
	void Stop();
	void AttachGui(HWND hwndMain);
	void HandleGuiSearch();
	void HandleGuiStopSearch();
}
