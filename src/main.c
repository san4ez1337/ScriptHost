
#include <stdio.h>
#include <windows.h>

#include "script_runner.h"

int main(void)
{
    wprintf(L"================================\n");
    wprintf(L"       ScriptHost v0.2\n");
    wprintf(L"================================\n");

    HRESULT hr = ScriptRunner_RunExpression(L"10 + 20");

    if (FAILED(hr))
    {
        wprintf(L"\nScript execution failed.\n");
        return 1;
    }

    wprintf(L"\nScriptHost finished successfully.\n");

    return 0;
}
