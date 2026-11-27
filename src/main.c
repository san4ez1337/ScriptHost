#include <stdio.h>
#include <windows.h>

#include "script_runner.h"

int wmain(int argc, wchar_t *argv[])
{
    wprintf(L"================================\n");
    wprintf(L"       ScriptHost v0.3\n");
    wprintf(L"================================\n");

    if (argc < 2)
    {
        wprintf(L"Usage: ScriptHost.exe <script.js>\n");
        return 1;
    }

    HRESULT hr = ScriptRunner_RunFile(argv[1]);

    if (FAILED(hr))
    {
        wprintf(L"\nScript execution failed: 0x%08lX\n",
            (unsigned long)hr);

        return 1;
    }

    wprintf(L"\nScriptHost finished successfully.\n");

    return 0;
}