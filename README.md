<div align="center">

# Kurs · Курс

**Currency converter for Windows · Конвертер валют для Windows**

[**Download Kurs.exe · Скачать Kurs.exe**](https://github.com/hazzder1no-art/Kurs-Windows/releases/latest/download/Kurs.exe) &nbsp; · &nbsp; [English](#english) &nbsp; · &nbsp; [Русский](#русский) &nbsp; · &nbsp; [CPU & RAM](#performance)

Windows 10 / 11 x64 &nbsp; • &nbsp; 160 currencies / валют &nbsp; • &nbsp; C++20 &nbsp; • &nbsp; Direct2D

<img src="docs/dark.png" width="31%" alt="Русский интерфейс, тёмная тема, рубли и доллары"> <img src="docs/light.png" width="31%" alt="Light theme with USD to EUR conversion"> <img src="docs/search.png" width="31%" alt="Currency search by name or ISO code">

</div>

## English

Kurs converts amounts in either direction in a single window. Choose a currency by name or code, type an amount in either panel and use the center arrows to swap currencies. Animated flags follow your selection.

**Getting started** — Download [Kurs.exe](https://github.com/hazzder1no-art/Kurs-Windows/releases/latest/download/Kurs.exe) and run it. The standalone executable includes the flags and a fallback rate snapshot. No installer or WebView2 is required. The executable is unsigned. A SHA-256 checksum is included in the [release](https://github.com/hazzder1no-art/Kurs-Windows/releases/latest).

- **Developer’s Telegram** — The button at the bottom opens [@AIGPTMarket](https://t.me/AIGPTMarket) in Telegram or your browser.
- **Language and theme** — The app starts in Russian on Russian-language Windows and in English otherwise. RU / EN switches the language for the current session. The sun or moon button changes the theme and saves it for next time.
- **Rates** — Kurs checks both providers at startup and every 30 seconds, including while minimized. The timer shows when the next check is due. Providers may cache quotes, so a check does not guarantee a price change.
- **Offline use** — If a request fails, Kurs keeps the most recent available quotes. The footer shows the provider and local quote time. For cross rates it shows the older of the two timestamps.
- **Privacy** — Amounts are converted locally. The app requests rate tables over HTTPS and stores the cache and theme in `%LOCALAPPDATA%\KursDesktop`.

## Русский

Курс пересчитывает сумму в обе стороны. Нажмите на код валюты, найдите нужную по названию или коду и введите сумму в любое из двух полей. Стрелки в центре меняют валюты местами. При смене валюты меняется и анимированный флаг.

**Запуск** — Скачайте [Kurs.exe](https://github.com/hazzder1no-art/Kurs-Windows/releases/latest/download/Kurs.exe) и откройте файл. Флаги и начальные курсы уже внутри. Установка и WebView2 не требуются. У EXE нет цифровой подписи. Контрольная сумма SHA-256 доступна [на странице выпуска](https://github.com/hazzder1no-art/Kurs-Windows/releases/latest).

- **Телеграмм разработчика** — Кнопка внизу окна открывает [@AIGPTMarket](https://t.me/AIGPTMarket) в Telegram или браузере.
- **Язык и тема** — Если язык интерфейса Windows русский, приложение запускается на русском. В остальных случаях включается английский. Кнопки RU / EN меняют язык до закрытия окна. Выбор светлой или тёмной темы сохраняется.
- **Обновление** — Курс проверяет оба источника при запуске и каждые 30 секунд, даже в свёрнутом окне. Таймер показывает время до следующего запроса. Источники могут возвращать сохранённые данные, поэтому цена за это время может не измениться.
- **Без интернета** — При сбое приложение использует последние доступные котировки. Внизу видны источник и местное время котировки. Для кросс-курса указано время более ранней из двух котировок.
- **Данные** — Программа рассчитывает суммы на компьютере. По HTTPS запрашиваются таблицы курсов. Кэш и тема хранятся в `%LOCALAPPDATA%\KursDesktop`.

<a id="performance"></a>
## Performance · Производительность

Windows x64 · Intel Core i9-11900F · 16 logical processors / логических процессоров · 1 процесс / process

| Window / Окно | CPU / ЦП | Private bytes / Частная память | Working set / Рабочий набор |
| --- | ---: | ---: | ---: |
| Active, animated / Активное с анимацией | 0.43% | 60.8 MiB | 56.7 MiB |
| Minimized / Свёрнутое | 0.02% | 60.7 MiB | 56.8 MiB |

**EN** · One local test of v1.0.0. After a 5-second warm-up, each CPU sample covered 8 seconds and was normalized across all logical processors. Memory was sampled at the end of each interval with psutil. Neither interval included the next 30-second network check. A separate Task Manager snapshot with the window open showed **0.6% CPU and 16.1 MB** in the Memory column. These memory counters measure different things. Results vary by system and workload.

**RU** · Один локальный тест версии 1.0.0. Через 5 секунд после запуска измерили среднюю загрузку всех логических процессоров за 8 секунд в каждом режиме. Память измерили с помощью psutil в конце каждого интервала. Следующий сетевой запрос в интервалы не попал. На отдельном снимке Диспетчера задач при открытом окне видны **0,6% ЦП и 16,1 МБ** в столбце «Память». Эти счётчики памяти различаются. Результаты зависят от компьютера и нагрузки.

| Same test / Тот же тест | Previous WebView2 build / Прежняя сборка | v1.0.0 |
| --- | ---: | ---: |
| Processes / Процессы | 7 | 1 |
| Active CPU / ЦП при активном окне | 1.91% | 0.43% |
| Active private bytes / Частная память | 267.1 MiB | 60.8 MiB |

Animation pauses when the window loses focus. Rendering stops when minimized.  
При потере фокуса флаги останавливаются. В свёрнутом окне отрисовка отключается.

## Data sources · Источники

[AwesomeAPI](https://docs.awesomeapi.com.br/api-de-moedas) · [ExchangeRate.fun](https://exchangerate.fun/)

Kurs requests 130 USD pairs from AwesomeAPI in one batch and uses the midpoint of bid and ask. For each currency it keeps the newest available quote. Rates are indicative and exclude fees. An optional AwesomeAPI key can be supplied through the Windows user environment variable `KURS_AWESOME_API_KEY`. Restart Kurs after setting it.

Курс запрашивает 130 пар к доллару США у AwesomeAPI одним запросом и берёт среднее между ценами покупки и продажи. Для каждой валюты выбирается самая свежая доступная котировка. Курсы справочные, без комиссий. Личный ключ AwesomeAPI можно указать в переменной среды пользователя Windows `KURS_AWESOME_API_KEY`. После этого перезапустите приложение.

## Build · Сборка

Visual Studio 2022 · Desktop development with C++ · Windows SDK

Run the following command from the project directory in **x64 Native Tools Command Prompt for VS 2022**.  
Откройте **x64 Native Tools Command Prompt for VS 2022** и выполните в папке проекта

```bat
build.cmd
```

Output / Результат — `Kurs.exe`. [Technical notes / Дополнительная информация](README.txt)

Flags / Флаги — [flag-icons](https://github.com/lipis/flag-icons) by Panayiotis Lipiridis · [MIT license for flags / Лицензия на флаги](flags-LICENSE.txt).

