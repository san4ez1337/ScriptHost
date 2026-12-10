//#define COBJMACROS
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#include <stdio.h>
#include <windows.h>
#include <ole2.h>
#include <oleauto.h>
#include <activscp.h>

#include "script_site.h"
#include "script_runner.h"
#include "app_object.h"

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


static HRESULT ScriptRunner_Run(
    const wchar_t *code,
    DWORD parseFlags
)
{
    HRESULT hr;
    HRESULT result = S_OK;

    BOOL comInitialized = FALSE;

    IActiveScript *engine = NULL;
    IActiveScriptParse *parser = NULL;
    IActiveScriptSite *site = NULL;
    IDispatch *app = NULL;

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
     * 4. Create App COM object
     */

    hr = AppObject_Create(&app);

    if (FAILED(hr))
    {
        PrintHRESULT(L"AppObject_Create", hr);
        result = hr;
        goto cleanup;
    }

    wprintf(L"[OK] App object created.\n");

    /*
     * 5. Create Script Site
     */

    hr = ScriptSite_Create(app, &site);

    if (FAILED(hr))
    {
        PrintHRESULT(L"ScriptSite_Create", hr);
        result = hr;
        goto cleanup;
    }

    /*
     * 6. Attach Script Site to engine
     */

    hr = IActiveScript_SetScriptSite(engine, site);

    if (FAILED(hr))
    {
        PrintHRESULT(L"SetScriptSite", hr);
        result = hr;
        goto cleanup;
    }

    /*
     * 7. Obtain IActiveScriptParse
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
     * 8. Initialize parser
     */

    hr = parser->lpVtbl->InitNew(parser);

    if (FAILED(hr))
    {
        PrintHRESULT(L"InitNew", hr);
        result = hr;
        goto cleanup;
    }

    /*
     * Register App as a named script item
     */

    hr = IActiveScript_AddNamedItem(
        engine,
        L"App",
        SCRIPTITEM_ISVISIBLE
    );

    if (FAILED(hr))
    {
        PrintHRESULT(L"AddNamedItem (App)", hr);
        result = hr;
        goto cleanup;
    }

    wprintf(L"[OK] App object registered.\n");

    /*
     * 9. Start script engine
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
     * 10. Execute JavaScript expression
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
        parseFlags,
        &scriptResult,
        &exceptionInfo
    );

    if (FAILED(hr))
    {
        PrintHRESULT(L"ParseScriptText", hr);

        // if (exceptionInfo.bstrDescription != NULL)
        // {
        //     wprintf(
        //         L"[JS ERROR] %ls\n",
        //         exceptionInfo.bstrDescription
        //     );
        // }

        result = hr;
        goto cleanup;
    }

    PrintVariant(&scriptResult);

    wprintf(L"[OK] Script executed successfully.\n");

cleanup:

    /*
     * 11. Release resources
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

    if (app != NULL)
    {
        app->lpVtbl->Release(app);
    }

    if (comInitialized)
    {
        CoUninitialize();
    }

    return result;
}


HRESULT ScriptRunner_RunExpression(const wchar_t *code)
{
    return ScriptRunner_Run(code, SCRIPTTEXT_ISEXPRESSION);
}


HRESULT ScriptRunner_RunCode(const wchar_t *code)
{
    return ScriptRunner_Run(code, 0);
}


HRESULT ScriptRunner_RunFile(const wchar_t *filePath)
{
    FILE *file = NULL;

    unsigned char *bytes = NULL;
    wchar_t *buffer = NULL;

    long fileSize;
    size_t readCount;

    int wideLength;
    HRESULT hr = S_OK;

    if (filePath == NULL)
        return E_INVALIDARG;

    /*
     * 1. Open file
     */

    file = _wfopen(filePath, L"rb");

    if (file == NULL)
    {
        wprintf(L"[ERROR] Cannot open script file.\n");
        return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    }

    /*
     * 2. Determine file size
     */

    if (fseek(file, 0, SEEK_END) != 0)
    {
        hr = E_FAIL;
        goto cleanup;
    }

    fileSize = ftell(file);

    if (fileSize < 0 || fileSize > INT_MAX)
    {
        hr = E_INVALIDARG;
        goto cleanup;
    }

    if (fseek(file, 0, SEEK_SET) != 0)
    {
        hr = E_FAIL;
        goto cleanup;
    }

    /*
     * 3. Read file into byte buffer
     */

    bytes = malloc((size_t)fileSize + 1);

    if (bytes == NULL)
    {
        hr = E_OUTOFMEMORY;
        goto cleanup;
    }

    readCount = fread(bytes, 1, (size_t)fileSize, file);

    if (readCount != (size_t)fileSize)
    {
        hr = E_FAIL;
        goto cleanup;
    }

    /*
     * 4. Detect encoding and convert to UTF-16
     */

    if (fileSize >= 2 &&
        bytes[0] == 0xFF &&
        bytes[1] == 0xFE)
    {
        /* UTF-16 LE */

        size_t contentSize = (size_t)fileSize - 2;

        if (contentSize % sizeof(wchar_t) != 0)
        {
            hr = E_INVALIDARG;
            goto cleanup;
        }

        wideLength = (int)(contentSize / sizeof(wchar_t));

        buffer = malloc(
            ((size_t)wideLength + 1) * sizeof(wchar_t)
        );

        if (buffer == NULL)
        {
            hr = E_OUTOFMEMORY;
            goto cleanup;
        }

        memcpy(
            buffer,
            bytes + 2,
            contentSize
        );

        buffer[wideLength] = L'\0';
    }
    else
    {
        /* UTF-8, optionally with BOM */

        size_t offset = 0;

        if (fileSize >= 3 &&
            bytes[0] == 0xEF &&
            bytes[1] == 0xBB &&
            bytes[2] == 0xBF)
        {
            offset = 3;
        }

        int byteLength = (int)((size_t)fileSize - offset);

        wideLength = MultiByteToWideChar(
            CP_UTF8,
            MB_ERR_INVALID_CHARS,
            (LPCCH)(bytes + offset),
            byteLength,
            NULL,
            0
        );

        if (wideLength == 0 && byteLength != 0)
        {
            hr = HRESULT_FROM_WIN32(GetLastError());
            goto cleanup;
        }

        buffer = malloc(
            ((size_t)wideLength + 1) * sizeof(wchar_t)
        );

        if (buffer == NULL)
        {
            hr = E_OUTOFMEMORY;
            goto cleanup;
        }

        if (byteLength != 0)
        {
            int converted = MultiByteToWideChar(
                CP_UTF8,
                MB_ERR_INVALID_CHARS,
                (LPCCH)(bytes + offset),
                byteLength,
                buffer,
                wideLength
            );

            if (converted == 0)
            {
                hr = HRESULT_FROM_WIN32(GetLastError());
                goto cleanup;
            }
        }

        buffer[wideLength] = L'\0';
    }

    /*
     * 5. Execute script
     */

    wprintf(L"[FILE] %ls\n", filePath);

    hr = ScriptRunner_RunCode(buffer);

cleanup:

    if (file != NULL)
        fclose(file);

    free(bytes);
    free(buffer);

    return hr;
}