[English](README.md) · [Русский](README.ru.md) · [**Українська**](README.uk.md)

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/brand/exodus-banner-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/assets/brand/exodus-banner-light.svg">
  <img alt="EXODUS" src="docs/assets/brand/exodus-banner-light.svg" width="100%">
</picture>

**Дослідження операційного середовища для Nintendo Switch, що виросло з історії 4IFIR.**

[Документація](docs/README.md) · [Стан](docs/public/STATUS.md) · [План розвитку](docs/public/ROADMAP.md) · [Авторство](docs/public/CREDITS.md)

## Навіщо я розвиваю EXODUS

Я хочу створити портативну систему, яка зберігає нативні застосунки Switch і дає іншим програмам узгоджене середовище виконання. Довгостроковий задум досліджує Horizon і резидентну FreeBSD, явне володіння апаратними ресурсами, спільну бібліотеку застосунків та настільні/ігрові сеанси. Це інженерні цілі з окремими критеріями приймання.

Я — **Mirbi (Garyu-tt)**, автор нинішньої концепції та архітектурного напряму EXODUS. **[Cooler3D](https://t.me/Cooler3D) створив 4IFIR**, проєкт, із якого виріс цей репозиторій. Його код, документація, учасники й ліцензії компонентів залишаються частиною проєкту; новий напрям не замінює їхнього авторства.

## Поточний стан

Зріз: **19 грудня 2026 року**, основна `main` на [`eb12bbad`](https://github.com/Garyu-tt/EXODUSx1/commit/eb12bbad256535212c3a5b8760a8f7698a9d80b5). Основна гілка, ланцюжки чернеткових інтеграцій і фізичне приймання відрізняються.

| Напрям | Підтвердження та межі |
| --- | --- |
| Kernel Bridge R01–R07 | Інтегровано хостові еталонні контракти, допуск, провайдери, життєвий цикл процесів, supervisor, shell та обмежений compositor. [Прийнята інтеграція #340](https://github.com/Garyu-tt/EXODUSx1/pull/340), [вихідний код](tools/kernel_bridge/) |
| Бібліотека застосунків | Імпорт каталогів Steam/homebrew/CorkDeck і захищені перевірками адаптери запуску. Запис у каталозі не доводить установлення, сумісності чи успішного виконання. [Посібник каталогу](exodus/README.md) |
| Окрема оболонка | Попередній перегляд SDL на хості та збирання Switch NRO із закріпленим донором CorkDeck. Збірка чи кадр на хості не означають приймання консолі. [Посібник оболонки](exodus/home/corkdeck/README.md) |
| Нове спільне оформлення | [Чернетка #428](https://github.com/Garyu-tt/EXODUSx1/pull/428) переносить вектори й навігацію Exoboot R02 на головний екран окремої оболонки; підтвердження стосуються хоста та збирання, фізичне приймання ще відкрите. |
| Резидентна FreeBSD / дві ОС | Дослідження й чернеткові інтеграції. Одночасна робота Horizon/FreeBSD, SSH під час нативної гри, передавання GPU/HID і відновлення на фізичній Switch тут не підтверджені. [Стан](docs/public/STATUS.md) |

Steam, Gamescope, KDE Plasma та сумісні PC-програми — цілі, а не заява про готову сумісність. QEMU, нативні референсні системи FreeBSD і хостові тести підтверджують кожен свою обмежену область. [Реєстр підтверджень](docs/public/STATUS.md).

## Архітектура та володіння ресурсами

Задум Tumor зберігає Horizon як бекенд нативних застосунків і апаратних служб, передаючи ширше середовище резидентному ядру FreeBSD. Це архітектурний напрям, а не продемонстроване фізичне розгортання двох ОС. [Архітектурне рішення #103](https://github.com/Garyu-tt/EXODUSx1/issues/103).

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/brand/exodus-architecture-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/assets/brand/exodus-architecture-light.svg">
  <img alt="EXODUSx1: архітектура" src="docs/assets/brand/exodus-architecture-light.svg" width="100%">
</picture>

Межі реалізації та інтеграції; підтвердження зазначено в пов’язаному реєстрі стану.

| Межа | Вихідний код або проєктне рішення |
| --- | --- |
| Допуск до платформи та версіоновані контракти служб | [Kernel Bridge R01](docs/exodus/KERNEL_BRIDGE_R01.md), [R02 admission](docs/exodus/KERNEL_BRIDGE_R02.md) |
| Життєвий цикл процесів, supervision і shell | [R04](docs/exodus/KERNEL_BRIDGE_R04.md), [R05](docs/exodus/KERNEL_BRIDGE_R05.md), [R06](docs/exodus/KERNEL_BRIDGE_R06.md) |
| Представлення | [R07 compositor](docs/exodus/KERNEL_BRIDGE_R07.md): обмежені поверхні всередині процесу; без заяв про KWin, Wayland або прискорення GPU |
| Нативні інтерфейси й маршрутизація бібліотеки | [Адаптер uLaunch](exodus/home/ulaunch/README.md), [оболонка CorkDeck](exodus/home/corkdeck/README.md) |
| Дослідження пам'яті | [EX-005](exodus/memory/README.md): виміряні приклади кодеків не підтверджують додаткової RAM консолі чи зростання FPS |

## Ознайомлення на хості

Почніть із наявних перевірок графа й переносного compositor. Потрібні Node.js і компілятор C11; прошивка не встановлюється.

```sh
git clone https://github.com/Garyu-tt/EXODUSx1.git
cd EXODUSx1
node tools/kernel_bridge/kernel_bridge.mjs --test
cc -std=c11 -Wall -Wextra -Werror -pedantic tools/kernel_bridge/compositor_test.c -o /tmp/exodus-compositor-check
/tmp/exodus-compositor-check
```

[Посібник оболонки SDL](exodus/home/corkdeck/README.md) перелічує окремі вимоги до донора, бібліотек і шрифту. [Історичні посібники 4IFIR](docs/history/README_4IFIR_2_7.en.md) описують вихідний проєкт; це не інструкції встановлення нинішнього експериментального середовища EXODUS.

## Філософія розробки

Я розвиваю нинішній напрям EXODUS з активним використанням великих мовних моделей та автономних ШІ-агентів. Я визначаю концепцію, архітектуру, вимоги й критерії приймання. Незалежні агенти беруть участь у реалізації, дослідженнях, оптимізації, налагодженні, тестах і рев'ю. Я вкладаю в цей процес значні особисті кошти, обчислювальні ресурси та час.

Якість — це коректність, відтворюваність і працездатна система. Експерименти, автоматизовані тести й подальші фізичні випробування мають зберігати видимими свої реальні межі. Успішний хостовий тест не підтверджує співіснування ядер на пристрої. Рішення людини, внесок агентів і стороннє авторство фіксуються окремо.

## Частина ширшої екосистеми

[Exoboot](https://github.com/Garyu-tt/exoboot) розвиває завантаження й відновлення; [Skrillex](https://github.com/Garyu-tt/skrillex) — трансляцію машинного коду; [ExoUI](https://github.com/Garyu-tt/ExoUI) — спільні нативні візуальні компоненти. Разом вони формують довгостроковий напрям Exodus в [екосистемі Mirbi](https://github.com/Garyu-tt/Garyu-tt).

Експерименти Linux в Exoboot/Skrillex не підтверджують співіснування Horizon/FreeBSD в цьому репозиторії. Кожній інтеграції потрібні власні закріплені вхідні дані, контракти володіння та фізичні підтвердження. Найближча робота — закрити поточні прогалини рев'ю й приймання перед ширшими заявами про настільне та ігрове середовище. [План розвитку](docs/public/ROADMAP.md).

## Авторство й ліцензії компонентів

Cooler3D і спільнота 4IFIR зберігають вихідне авторство. Успадковану роботу Atmosphère, Hekate, libnx, RetroNX, Ultrahand, uLaunch, CorkDeck/Autorun та інших учасників відображено в [Credits](docs/public/CREDITS.md), [вихідному ліцензійному реєстрі](docs/LICENSES.md) та [повідомленнях про сторонні компоненти](docs/public/THIRD_PARTY_NOTICES.md).

Єдиного нового ліцензійного дозволу для всього дерева немає. Умови GPL-2.0-only оболонки, повідомлення підготовленого донора та наявні умови кожного компонента збережено. EXODUS — незалежний проєкт, не пов'язаний із Nintendo, Valve та FreeBSD.

[Завдання](https://github.com/Garyu-tt/EXODUSx1/issues) · [Відкриті PR](https://github.com/Garyu-tt/EXODUSx1/pulls) · [Actions](https://github.com/Garyu-tt/EXODUSx1/actions) · [Релізи](https://github.com/Garyu-tt/EXODUSx1/releases)
