# ScriptHost

**Нативный хост ActiveX Script, написанный на чистом C для Windows x64.**

ScriptHost — это нативное приложение для Windows, предназначенное для размещения и выполнения движка Microsoft JScript с использованием API Windows Active Scripting.

## Возможности

- Инициализация и управление COM.
- Создание экземпляра движка JScript через `CoCreateInstance`.
- Собственная реализация интерфейса `IActiveScriptSite`.
- Интеграция с интерфейсом `IActiveScriptParse64`.
- Выполнение JavaScript-выражений.
- Получение результатов выполнения через `VARIANT`.
- Управление жизненным циклом COM-объектов и освобождение ресурсов.

## Технологический стек

| Компонент | Технология |
|---|---|
| Язык программирования | C |
| Платформа | Windows x64 |
| Компилятор | LLVM Clang (`clang-cl`) |
| Среда сборки | Visual Studio Build Tools |
| API | Windows COM / Active Scripting |
| Скриптовый движок | Microsoft JScript |

## Зависимости

### Инструменты разработки

- Windows 10/11 SDK
- Visual Studio Build Tools
- LLVM Clang

### Библиотеки Windows

- `Ole32.lib`
- `OleAut32.lib`

### Системные компоненты

- COM
- Windows Active Scripting API
- Microsoft JScript Engine (`jscript.dll`)

На данный момент сторонние библиотеки не требуются.

## Сборка

Клонируйте репозиторий:

```powershell
git clone https://github.com/san4ez1337/ScriptHost.git
cd ScriptHost
```

Запустите скрипт сборки:

```powershell
.\build.bat
```

После успешной сборки исполняемый файл будет находиться по следующему пути:

```text
build/ScriptHost.exe
```

## Запуск

```powershell
.\build\ScriptHost.exe
```

В текущей версии выполняется тестовое JavaScript-выражение:

```javascript
10 + 20
```

Ожидаемый результат:

```text
[RESULT] 30
```

## Структура проекта

```text
ScriptHost/
├── .vscode/
├── build/
├── include/
├── src/
├── tests/
├── scripts/
├── build.bat
├── README.md
└── .gitignore
```

## Статус разработки

**Текущая версия: 0.2 — ранняя стадия разработки.**

Реализовано:

- Инициализация COM.
- Создание экземпляра движка JScript.
- Реализация Script Site (`IActiveScriptSite`).
- Выполнение JavaScript-выражений.
- Получение и обработка результатов выполнения.

В планах:

- Собственные хост-объекты на основе `IDispatch`.
- Реализация функциональности `App.Log()`.
- Выполнение JavaScript-файлов.
- Улучшенная обработка исключений.
- Переносимая конфигурация сборки.
- Автоматизированное тестирование.

## Ограничения

В настоящее время ScriptHost использует устаревший скриптовый движок Microsoft JScript.

Он не является средой выполнения Node.js или современным движком ECMAScript.

**Не рекомендуется выполнять недоверенные скрипты.** Текущая реализация не предоставляет изолированную среду выполнения (песочницу), которая могла бы защитить систему от потенциально опасного кода.