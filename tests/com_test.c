#define COBJMACROS

#include <stdio.h>
#include <windows.h>
#include <ole2.h>
#include <activscp.h>

int main(void)
{
    HRESULT hr;
    IActiveScript *engine = NULL;
    CLSID clsid;
    IID iid;

    printf("=== ActiveX Script Engine Test ===\n\n");

    // 1. Инициализация COM
    hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);

    if (FAILED(hr))
    {
        printf("[ERROR] CoInitializeEx: 0x%08lX\n",
               (unsigned long)hr);
        return 1;
    }

    printf("[OK] COM Initialized.\n");

    // 2. Получение CLSID движка JSctipt
    hr = CLSIDFromString(
        L"{F414C260-6AC0-11CF-B6D1-00AA00BBBB58}",
        &clsid
    );

    if (FAILED(hr))
    {
        printf("[ERROR] CLSIDFromString: 0x%08lX\n",
               (unsigned long)hr);
        CoUninitialize();
        return 1;
    }

    // 3. Получаем IID IActiveScript
    hr = IIDFromString(
        L"{BB1A2AE1-A4F9-11CF-8F20-00805F2CD064}",
        &iid
    );

    if (FAILED(hr))
    {
        printf("[ERROR] IIDFromString: 0x%08lX\n",
               (unsigned long)hr);
        CoUninitialize();
        return 1;
    }

    // 4. Создаем JScript Engine
    hr = CoCreateInstance(
        &clsid,
        NULL,
        CLSCTX_INPROC_SERVER,
        &iid,
        (void**)&engine
    );

    if (FAILED(hr))
    {
        printf("[ERROR] CoCreateInstance: 0x%08lX\n",
               (unsigned long)hr);
        CoUninitialize();
        return 1;
    }

    printf("[OK] JScript Engine created!\n");

    // 5. Освобождаем COM-интерфейс
    IActiveScript_Release(engine);

    printf("[OK] Engine released.\n");

    // 6. Завершаем работу COM
    CoUninitialize();

    printf("[OK] COM uninitialized.\n");
    printf("\nTest completed successfully.\n\n");

    return 0;
}