//#define COBJMACROS

#include <stdio.h>
#include <windows.h>
#include <ole2.h>
#include <oleauto.h>
#include <activscp.h>

#include "script_site.h"
#include "script_runner.h"

static const wchar_t *JScriptCLSID =
    L"{F414C260-6AC0-11CF-B6D1-00AA00BBBB58}";

static const wchar_t *ActiveScriptIID =
    L"{BB1A2AE1-A4F9-11CF-8F20-00805F2CD064}";

static const wchar_t *ActiveScriptParseIID =
    L"{C7EF7658-E1EE-480E-97EA-D52CB4D76D17}";


static void PrintHRESULT(const wchar_t *operation, HRESULT hr)
{
    wprintf(L"[ERROR] %ls failed: 0x%08lX\n", operation, (unsigned long)hr);
}


static void PrintVariant(const VARIANT *value)
{
    VARIANT converted;

    VariantInit(&converted);

    HRESULT hr = VariantChangeType(
        &converted,
        (VARIANT *)value,
        0,
        VT_BSTR
    );

    if (SUCCEEDED(hr))
    {
        wprintf(L"[RESULT] %ls\n", converted.bstrVal);
    }
    else
    {
        PrintHRESULT(L"VariantChangeType", hr);
    }

    VariantClear(&converted);
}


HRESULT ScriptRunner_RunExpression(const wchar_t *code)
{
    HRESULT hr;
    HRESULT result = S_OK;

    BOOL comInitialized = FALSE;

    IActiveScript *engine = NULL;
    IActiveScriptParse *parser = NULL;
    IActiveScriptSite *site = NULL;

    CLSID clsid;
    IID iidEngine;
    IID iidParser;

    VARIANT scriptResult;
    EXCEPINFO exceptionInfo;

    VariantInit(&scriptResult);
    ZeroMemory(&exceptionInfo, sizeof(exceptionInfo));

    if (code == NULL)
    {
        return E_INVALIDARG;
    }

    wprintf(L"\n=== ScriptRunner ===\n");

    /*
     * 1. Initialize COM
     */

    hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);

    if (FAILED(hr))
    {
        PrintHRESULT(L"CoInitializeEx", hr);
        return hr;
    }

    comInitialized = TRUE;

    /*
     * 2. Resolve COM identifiers
     */

    hr = CLSIDFromString(JScriptCLSID, &clsid);

    if (FAILED(hr))
    {
        PrintHRESULT(L"CLSIDFromString", hr);
        result = hr;
        goto cleanup;
    }

    hr = IIDFromString(ActiveScriptIID, &iidEngine);

    if (FAILED(hr))
    {
        PrintHRESULT(L"IIDFromString (IActiveScript)", hr);
        result = hr;
        goto cleanup;
    }

    hr = IIDFromString(ActiveScriptParseIID, &iidParser);

    if (FAILED(hr))
    {
        PrintHRESULT(L"IIDFromString (IActiveScriptParse)", hr);
        result = hr;
        goto cleanup;
    }

    /*
     * 3. Create JScript engine
     */

    hr = CoCreateInstance(
        &clsid,
        NULL,
        CLSCTX_INPROC_SERVER,
        &iidEngine,
        (void **)&engine
    );

    if (FAILED(hr))
    {
        PrintHRESULT(L"CoCreateInstance", hr);
        result = hr;
        goto cleanup;
    }

    wprintf(L"[OK] JScript engine created.\n");

    /*
     * 4. Create Script Site
     */

    hr = ScriptSite_Create(&site);

    if (FAILED(hr))
    {
        PrintHRESULT(L"ScriptSite_Create", hr);
        result = hr;
        goto cleanup;
    }

    /*
     * 5. Attach Script Site to engine
     */

    hr = IActiveScript_SetScriptSite(engine, site);

    if (FAILED(hr))
    {
        PrintHRESULT(L"SetScriptSite", hr);
        result = hr;
        goto cleanup;
    }

    /*
     * 6. Obtain IActiveScriptParse
     */

    hr = IActiveScript_QueryInterface(
        engine,
        &iidParser,
        (void **)&parser
    );

    if (FAILED(hr))
    {
        PrintHRESULT(L"QueryInterface (IActiveScriptParse)", hr);
        result = hr;
        goto cleanup;
    }

    /*
     * 7. Initialize parser
     */

    hr = parser->lpVtbl->InitNew(parser);

    if (FAILED(hr))
    {
        PrintHRESULT(L"InitNew", hr);
        result = hr;
        goto cleanup;
    }

    /*
     * 8. Start script engine
     */

    hr = IActiveScript_SetScriptState(
        engine,
        SCRIPTSTATE_STARTED
    );

    if (FAILED(hr))
    {
        PrintHRESULT(L"SetScriptState", hr);
        result = hr;
        goto cleanup;
    }

    wprintf(L"[OK] JScript engine started.\n");

    /*
     * 9. Execute JavaScript expression
     */

    wprintf(L"[JS] %ls\n", code);

    hr = parser->lpVtbl->ParseScriptText(
        parser,
        code,
        NULL,
        NULL,
        NULL,
        0,
        0,
        SCRIPTTEXT_ISEXPRESSION,
        &scriptResult,
        &exceptionInfo
    );

    if (FAILED(hr))
    {
        PrintHRESULT(L"ParseScriptText", hr);

        if (exceptionInfo.bstrDescription != NULL)
        {
            wprintf(
                L"[JS ERROR] %ls\n",
                exceptionInfo.bstrDescription
            );
        }

        result = hr;
        goto cleanup;
    }

    PrintVariant(&scriptResult);

    wprintf(L"[OK] Script executed successfully.\n");

cleanup:

    /*
     * 10. Release resources
     */

    VariantClear(&scriptResult);

    if (exceptionInfo.bstrSource)
        SysFreeString(exceptionInfo.bstrSource);

    if (exceptionInfo.bstrDescription)
        SysFreeString(exceptionInfo.bstrDescription);

    if (exceptionInfo.bstrHelpFile)
        SysFreeString(exceptionInfo.bstrHelpFile);

    if (engine != NULL)
    {
        IActiveScript_Close(engine);
    }

    if (parser != NULL)
    {
        parser->lpVtbl->Release(parser);
    }

    if (engine != NULL)
    {
        IActiveScript_Release(engine);
    }

    if (site != NULL)
    {
        IActiveScriptSite_Release(site);
    }

    if (comInitialized)
    {
        CoUninitialize();
    }

    return result;
}
