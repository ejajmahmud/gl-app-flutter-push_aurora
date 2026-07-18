[EN](README.md) | **RU**

# push_aurora

### Описание

Этот плагин является реализацией пакета [push](https://pub.dev/packages/push) для операционной системы Аврора и предназначен для обработки push-уведомлений.

Плагин представляет собой платформенную реализацию плагина на c++ и [компонент на dart](#pushaurora) для дополнительного взаимодействия с платформенной частью.

Оригинальный ReadMe push-плагина: [README](https://github.com/ben-xD/push/blob/20ede5ecf3fcdaa69bcd35389d8d295302832a2e/README.md)

ReadMe примера использования: [README](example/README.ru.md)

#### Быстрый запуск

```dart
    final pushAuroraPlugin = Push.instance;
    await PushAurora.setApplicationId("example");
```

#### Оcобенности

#### PushAurora

PushAurora - это dart-класс плагина, который представляет собой обертку для дополнительного взаимодействия с нативным кодом посредством MethodChannel. Оригинальный dart-класс Push не предоставляет весь функционал, необходимый для взаимодействия с нативным кодом на операционной системе Аврора. PushAurora предоставляет три статических метода:

#### Настройка applicationId

Регистрационный идентификатор приложения плагин получает с помощью метода `setApplicationId()` класса PushAurora. ***Метод должен быть вызван только после инициализации плагина***. В случае, если не передать плагину идентификатор, приложение не будет зарегистрировано для получения пуш-уведомлений от Аврора Центр. Если последовательно передать плагину несколько идентификаторов, актуальным будет считаться последний переданный. После запуска приложения идентификатор хранится в каталоге данных пользователя в файле `PushNotificationsApplicationId`, доступном только текущему пользователю и текущему приложению, что соответствует `Aurora::Application::filesDir(false)`. Подробнее про это можно узнать [здесь](https://developer.auroraos.ru/doc/software_development/reference/user_data). Пример использования метода:

```dart
    final pushAuroraPlugin = Push.instance;
    await PushAurora.setApplicationId("example");
```

#### Состояние приложения

Приложение, использующее плагин на ОС Аврора, должно явно передавать [состояние приложения](https://api.flutter.dev/flutter/dart-ui/AppLifecycleState.html) с помощью метода `handleStateChange()` класса PushAurora. Это необходимо для определения формата оповещения: фоновое или на переднем плане. В качестве аргумента метода ожидается текущее состояние приложения ([AppLifecycleState](https://api.flutter.dev/flutter/widgets/AppLifecycleListener-class.html)).

В случае передачи состояния `resumed` плагин будет считать, что приложение открыто на переднем плане и не покажет системное оповещение. Во всех остальных случаях плагин будет показывать системное оповещение на устройстве и предоставлять возможность обрабатывать его с помощью `OnBackgroundMessage`.

В случае, если не передавать текущее состояние приложения плагину, все пришедшие пуш-уведомления считаются фоновыми, следовательно, будут отображены и обработаны с помощью `OnBackgroundMessage`. В этом случае обработчики `OnMessage` не будут вызваны.

Пример использования `handleStateChange`:
```dart
import 'package:push_aurora/push_aurora.dart';

AppLifecycleListener(
    onStateChange: (AppLifecycleState state) async =>
        await PushAurora.handleStateChange(state)
);

PushAurora.handleStateChange(AppLifecycleState.resumed);
```

Отдельный вызов `handleStateChange` необходим, так как `AppLifecycleListener` не реагирует на запуск приложения и не сообщает об этом плагину.

#### Информация об ошибках регистрации

Класс PushAurora позволяет получать код и описание последней известной ошибки регистрации приложения на получение пуш-уведомлений. Для этого можно обратиться к методу `getRegistrationFailureError()`. Он обращается к методам `error()` и `errorMessage()` класса `Aurora::PushNotifications::Client` и возвращает код и описание последней ошибки в формате String в случае ошибки или null в случае, когда ошибок нет. Обратите внимание, что метод возвращает информацию **только об одной - *последней* - ошибке**. Коды и описание ошибок можно посмотреть в официальной документации в [описании класса Client](https://developer.auroraos.ru/doc/software_development/reference/push_notifications/aurorapushnotifications_module/client#error).

#### Платформенные компоненты Pigeon

Информация только для разработчиков плагина.

Оригинальный плагин для взаимодействия с платформенной частью использует код, сгенерированный с помощью [Pigeon](https://pub.dev/packages/pigeon). Однако, если сгенерировать платформенную часть для использования в ОС Аврора, то будут появляться ошибки компиляции.

Это связано с тем, что Pigeon генерирует класс RemoteMessage раньше, чем класс Notification. Это приводит к ошибке компиляции, поскольку в RemoteMessage используется Notification, а в С++ важен порядок расположения классов в файле. Чтобы решить эту проблему, вам необходимо самостоятельно поменять местами классы RemoteMessage и Notification в файлах .h и .cpp.

### Сборка и установка

**pubspec.yaml**

```yaml
dependencies:
    push: ^3.3.3
    push_aurora:
        git:
            url: https://developer.auroraos.ru/git/flutter/flutter-community-plugins/push_aurora.git
```

**main.cpp**

```cpp
#include "generated_plugin_registrant.h"
#include <flutter/flutter_compatibility_qt.h> // <--- enable QT

int main(int argc, char *argv[]) {
    aurora::FlutterApp app(argc, argv);
    aurora::EnableQtCompatibility(); // <--- enable QT

    return app.exec();
}
```

**.desktop**

#### аргумент %u и DBus служба

По умолчанию приложение будет запускаться в случае, если пришло фоновое уведомление. Чтобы при получении фоновых уведомлений приложение не запускалось автоматически, в строку команды запуска приложения нужно добавить аргумент `%u`. В этом случае для запуска приложения необходимо будет нажать на уведомление.

```desktop
Exec=/usr/bin/ru.aurora.push_aurora_example %u
```

Помимо этого, для корректной работы DBus-службы нужно добавить следующие строки:

```desktop
[X-Application]
Permissions=PushNotifications;UserDirs

ExecDBus=/usr/bin/ru.aurora.push_aurora_example
ExportDBusInterfaces=ru.aurora.NotificationTapHandler
```

#### Отключение автогенерации

Чтобы предыдущие настройки **.desktop** не пропали при следующей сборке приложения, удалите строку, отвечающую за автогенерацию файла:

```desktop
# This file will be recreated at the next build. To avoid this, delete this line.
```

### Оглавление

- [Описание](#описание)
- [Особенности](#оcобенности)
    - [dart-компонент PushAurora](#pushaurora)
        - [Настройка applicationId](#настройка-applicationid)
        - [Состояние приложения](#состояние-приложения)
        - [Информация об ошибках регистрации](#информация-об-ошибках-регистрации)
    - [Платформенные компоненты Pigeon](#платформенные-компоненты-pigeon)
- [Сборка и установка](#сборка-и-установка)
- [Совместимость](#совместимость)
- [Правила использования](#правила-использования)

### Совместимость

* Aurora OS: 5.1.3+
* Flutter 3.32.7

### Правила использования

* Исходный код проекта предоставляется по [лицении](LICENSE.BSD-3-Clause.md), которая позволяет использовать его в сторонних приложениях.
* Для участия в развитии проекта, пожалуйста, ознакомьтесь с [cоглашением](https://developer.auroraos.ru/git/flutter/demos/call_api/-/blob/master/CONTRIBUTING.md) участника.
Если Вы планируете присылать свой исходный код для включения в состав проекта, Вам понадобится принять [условия CLA](https://developer.auroraos.ru/git/wiki/-/wikis/CLA.ru).
* Информация об участниках указана в файле [AUTHORS](AUTHORS)
* [Кодекс поведения](https://developer.auroraos.ru/git/wiki/-/wikis/Code_of_Conduct.ru) —  это действующий набор правил компании «Открытая Мобильная Платформа», который информирует об ожиданиях по взаимодействию между членами сообщества при общении и работе над проектами.
