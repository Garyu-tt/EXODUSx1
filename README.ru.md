[English](README.md) · [**Русский**](README.ru.md) · [Українська](README.uk.md)

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/brand/exodus-banner-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/assets/brand/exodus-banner-light.svg">
  <img alt="EXODUS" src="docs/assets/brand/exodus-banner-light.svg" width="100%">
</picture>

**Исследование операционной среды для Nintendo Switch, выросшее из истории 4IFIR.**

[Документация](docs/README.md) · [Статус](docs/public/STATUS.md) · [План развития](docs/public/ROADMAP.md) · [Авторство](docs/public/CREDITS.md)

## Зачем я развиваю EXODUS

Я хочу создать портативную систему, которая сохраняет нативные приложения Switch и даёт другим программам согласованную среду исполнения. Долгосрочный замысел исследует Horizon и резидентную FreeBSD, явное владение аппаратными ресурсами, общую библиотеку приложений и настольные/игровые сеансы. Это инженерные цели с отдельными критериями приёмки.

Я — **Mirbi (Garyu-tt)**, автор нынешней концепции и архитектурного направления EXODUS. **[Cooler3D](https://t.me/Cooler3D) создал 4IFIR**, проект, из которого вырос этот репозиторий. Его код, документация, участники и лицензии компонентов остаются частью проекта; новое направление не заменяет их авторство.

## Текущее состояние

Срез: **19 декабря 2026 года**, основная `main` на [`eb12bbad`](https://github.com/Garyu-tt/EXODUSx1/commit/eb12bbad256535212c3a5b8760a8f7698a9d80b5). Основная ветка, цепочки черновых интеграций и физическая приёмка различаются.

| Направление | Подтверждения и границы |
| --- | --- |
| Kernel Bridge R01–R07 | Интегрированы хостовые эталонные контракты, допуск, провайдеры, жизненный цикл процессов, supervisor, shell и ограниченный compositor. [Принятая интеграция #340](https://github.com/Garyu-tt/EXODUSx1/pull/340), [исходники](tools/kernel_bridge/) |
| Библиотека приложений | Импорт каталогов Steam/homebrew/CorkDeck и защищённые проверками адаптеры запуска. Запись в каталоге не доказывает установку, совместимость или успешное исполнение. [Руководство каталога](exodus/README.md) |
| Отдельная оболочка | Предпросмотр SDL на хосте и сборка Switch NRO с закреплённым донором CorkDeck. Сборка или кадр на хосте не означают приёмку консоли. [Руководство оболочки](exodus/home/corkdeck/README.md) |
| Новое общее оформление | [Черновик #428](https://github.com/Garyu-tt/EXODUSx1/pull/428) переносит векторы и навигацию Exoboot R02 на главный экран отдельной оболочки; подтверждения относятся к хосту и сборке, физическая приёмка ещё открыта. |
| Резидентная FreeBSD / две ОС | Исследования и черновые интеграции. Одновременная работа Horizon/FreeBSD, SSH во время нативной игры, передача GPU/HID и восстановление на физической Switch здесь не подтверждены. [Статус](docs/public/STATUS.md) |

Steam, Gamescope, KDE Plasma и совместимые PC-программы — цели, а не заявление о готовой совместимости. QEMU, нативные референсные системы FreeBSD и хостовые тесты подтверждают каждый свою ограниченную область. [Реестр подтверждений](docs/public/STATUS.md).

## Архитектура и владение ресурсами

Замысел Tumor сохраняет Horizon как бэкенд нативных приложений и аппаратных служб, передавая более широкую среду резидентному ядру FreeBSD. Это архитектурное направление, а не продемонстрированное физическое развёртывание двух ОС. [Архитектурное решение #103](https://github.com/Garyu-tt/EXODUSx1/issues/103).

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/brand/exodus-architecture-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/assets/brand/exodus-architecture-light.svg">
  <img alt="EXODUSx1: архитектура" src="docs/assets/brand/exodus-architecture-light.svg" width="100%">
</picture>

Границы реализации и интеграции; подтверждения указаны в связанном реестре состояния.

| Граница | Исходники или проектное решение |
| --- | --- |
| Допуск к платформе и версионированные контракты служб | [Kernel Bridge R01](docs/exodus/KERNEL_BRIDGE_R01.md), [R02 admission](docs/exodus/KERNEL_BRIDGE_R02.md) |
| Жизненный цикл процессов, supervision и shell | [R04](docs/exodus/KERNEL_BRIDGE_R04.md), [R05](docs/exodus/KERNEL_BRIDGE_R05.md), [R06](docs/exodus/KERNEL_BRIDGE_R06.md) |
| Представление | [R07 compositor](docs/exodus/KERNEL_BRIDGE_R07.md): ограниченные поверхности внутри процесса; без заявлений о KWin, Wayland или ускорении GPU |
| Нативные интерфейсы и маршрутизация библиотеки | [Адаптер uLaunch](exodus/home/ulaunch/README.md), [оболочка CorkDeck](exodus/home/corkdeck/README.md) |
| Исследование памяти | [EX-005](exodus/memory/README.md): измеренные примеры кодеков не подтверждают дополнительную RAM консоли или рост FPS |

## Знакомство на хосте

Начните с существующих проверок графа и переносимого compositor. Нужны Node.js и компилятор C11; прошивка не устанавливается.

```sh
git clone https://github.com/Garyu-tt/EXODUSx1.git
cd EXODUSx1
node tools/kernel_bridge/kernel_bridge.mjs --test
cc -std=c11 -Wall -Wextra -Werror -pedantic tools/kernel_bridge/compositor_test.c -o /tmp/exodus-compositor-check
/tmp/exodus-compositor-check
```

[Руководство оболочки SDL](exodus/home/corkdeck/README.md) перечисляет отдельные требования к донору, библиотекам и шрифту. [Исторические руководства 4IFIR](docs/history/README_4IFIR_2_7.en.md) описывают исходный проект; это не инструкции установки нынешней экспериментальной среды EXODUS.

## Философия разработки

Я развиваю нынешнее направление EXODUS с активным использованием больших языковых моделей и автономных ИИ-агентов. Я определяю концепцию, архитектуру, требования и критерии приёмки. Независимые агенты участвуют в реализации, исследованиях, оптимизации, отладке, тестах и ревью. Я вкладываю в этот процесс значительные личные средства, вычислительные ресурсы и время.

Качество — это корректность, воспроизводимость и работающая система. Эксперименты, автоматизированные тесты и последующие физические испытания должны сохранять видимыми свои реальные границы. Успешный хостовый тест не подтверждает сосуществование ядер на устройстве. Решения человека, вклад агентов и стороннее авторство фиксируются отдельно.

## Часть более широкой экосистемы

[Exoboot](https://github.com/Garyu-tt/exoboot) развивает загрузку и восстановление; [Skrillex](https://github.com/Garyu-tt/skrillex) — трансляцию машинного кода; [ExoUI](https://github.com/Garyu-tt/ExoUI) — общие нативные визуальные компоненты. Вместе они формируют долгосрочное направление Exodus в [экосистеме Mirbi](https://github.com/Garyu-tt/Garyu-tt).

Эксперименты Linux в Exoboot/Skrillex не подтверждают сосуществование Horizon/FreeBSD в этом репозитории. Каждой интеграции нужны собственные закреплённые входные данные, контракты владения и физические подтверждения. Ближайшая работа — закрыть текущие пробелы ревью и приёмки перед более широкими заявлениями о настольной и игровой среде. [План развития](docs/public/ROADMAP.md).

## Авторство и лицензии компонентов

Cooler3D и сообщество 4IFIR сохраняют исходное авторство. Унаследованная работа Atmosphère, Hekate, libnx, RetroNX, Ultrahand, uLaunch, CorkDeck/Autorun и других участников отражена в [Credits](docs/public/CREDITS.md), [исходном лицензионном реестре](docs/LICENSES.md) и [уведомлениях о сторонних компонентах](docs/public/THIRD_PARTY_NOTICES.md).

Единого нового лицензионного разрешения для всего дерева нет. Условия GPL-2.0-only оболочки, уведомления подготовленного донора и существующие условия каждого компонента сохранены. EXODUS — независимый проект, не связанный с Nintendo, Valve и FreeBSD.

[Задачи](https://github.com/Garyu-tt/EXODUSx1/issues) · [Открытые PR](https://github.com/Garyu-tt/EXODUSx1/pulls) · [Actions](https://github.com/Garyu-tt/EXODUSx1/actions) · [Релизы](https://github.com/Garyu-tt/EXODUSx1/releases)
