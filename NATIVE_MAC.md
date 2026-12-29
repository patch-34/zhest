# ZHEST Native 0.3.0 · AU + VST3 for macOS

Experimental C++17 port of ZHEST (Battery) 1.2.4 in the `native-mac` branch. The JSFX and its ReaPack installation are independent. This is a local development build. The AU and VST3 embed the three original PNG panels. The 16 existing sound parameters keep their IDs. Case is an independent choice saved with each instance.

[Инструкция по-русски](#сборка-на-маке)

## Universal installer · 0.3.0 test

Use the **patch34-ZHEST-Universal-test** artifact from a successful [installer workflow](https://github.com/patch-34/zhest/actions/workflows/zhest-universal.yml). This is a temporary unsigned test package. There is no Developer ID signature or Apple notarization. The plug-ins have local ad hoc code signatures for Apple silicon.

1. Quit all audio hosts. To keep your previous builds, copy the two bundles listed below outside your plug-in folders first. The package replaces selected bundles in place and makes no automatic backup.
2. Extract the ZIP and open `patch34_ZHEST_0.3.0_Universal_test.pkg`. Choose **Audio Unit (AU)**, **VST3** or both. Only the current account is targeted. Unchecked formats are left in place.
3. Reopen REAPER and rescan. The VST path must include `~/Library/Audio/Plug-Ins/VST3`. Look for **P34 ZHEST**. To undo, quit your hosts and replace only the selected plug-ins with the saved copies.

For local packaging on macOS with Command Line Tools, CMake and Python 3, run the following from the checkout. The universal build targets macOS 12 or later. It lives separately from `Native/build`.

```bash
bash Native/Universal.command &&
bash Native/Package.command
```

The installer and SHA-256 file appear in `Native/build-universal/dist/`. Neither command installs the package. CI runs installation tests only on disposable GitHub-hosted Macs. A local test does not exercise Gatekeeper's first-open checks on downloaded files.

## Тестовый установщик для Intel и Apple Silicon

Скачай ZIP **patch34-ZHEST-Universal-test** из успешного запуска [сборки установщика](https://github.com/patch-34/zhest/actions/workflows/zhest-universal.yml). Внутри лежат установщик без подписи Developer ID и файл с контрольной суммой. Пакет не проходил нотарификацию Apple.

Закрой DAW. Если хочешь сохранить предыдущие сборки, скопируй их за пределы папок плагинов. Распакуй ZIP и открой файл `.pkg`. По умолчанию выбраны оба формата. Установщик заменит только выбранные плагины в домашней папке без автоматической резервной копии.

- `~/Library/Audio/Plug-Ins/Components/P34 ZHEST.component`
- `~/Library/Audio/Plug-Ins/VST3/P34 ZHEST.vst3`

Перезапусти REAPER и проверь **P34 ZHEST** в списке FX. При необходимости повтори сканирование. Для отката закрой DAW и верни сохранённые копии на место.

## Battery in 0.3.0

Each instance has 180 seconds of playing time. MIDI notes and the built-in test note use charge through the end of their envelopes, including Release. Overlapping notes count once per frame. A held key at zero sustain stops using charge when the envelope reaches zero. A silent track, an idle host and time away from a saved project cost nothing. A live keyboard still uses charge with the transport stopped. The meter measures synthesis before the DAW mixer, so lowering a track fader does not pause it.

The plug-in reads the same `chargeSeconds` field as 0.2.0. Reloading preserves the saved amount. The low-battery threshold remains 54 seconds. See the [REAPER test session](Checks/0.3.0/README.md).

## Native editor

These images come from the [JUCE editor check](https://github.com/patch-34/zhest/actions/runs/52388635792) on Linux at 680 × 340. The macOS font may differ slightly.

| Board | Radio |
| --- | --- |
| ![Board](media/native-0.2.0/Board.jpg) | ![Radio](media/native-0.2.0/Radio.jpg) |
| **Tape** | **Inside the lid** |
| ![Tape](media/native-0.2.0/Tape.jpg) | ![Inside](media/native-0.2.0/Inside.jpg) |

## Updating from 0.1.0 or 0.2.0

Close the host. Run these commands in the existing checkout and press **y** to install.

```bash
cd "$HOME/ZHEST-native-mac" &&
git pull --ff-only &&
bash Native/Build.command &&
bash Native/Install.command
```

Click the folded lower-right corner to look under the lid. Click the name beside **CASE** to cycle Board, Radio and Tape. **CLOSE** returns to the chosen face. Click a choice, drag a number horizontally or vertically, or use the wheel. Hold Shift for fine dragging.

The three switches cycle waveform, arpeggio and bit depth. Hover to see their symbols. Scroll over waveform to adjust pulse duty. Drag up on the big knob for output and the small one for release. Hold the red button for glitch. Recharge with the small yellow button on Board or the small black button on Radio and Tape. For a test note click the plain strip above the red button on Board, the space below the dial on Radio or the speaker grille on Tape.

## Local build

Install Apple's Command Line Tools if needed (`xcode-select --install`). Install [CMake 3.22 or newer](https://cmake.org/download/) from the stable macOS universal DMG by dragging CMake into Applications. Open CMake once in Finder. No PATH change is needed. Use a fresh directory for the clone.

```bash
git clone --single-branch --branch native-mac https://github.com/patch-34/zhest.git "$HOME/ZHEST-native-mac" &&
cd "$HOME/ZHEST-native-mac/Native" &&
bash Build.command
```

The first build needs internet access. CMake fetches [JUCE 8.0.12](https://github.com/juce-framework/JUCE/tree/29396c22c93392d6738e021b83196283d6e4d850) at a fixed commit. See [JUCE licensing and dependencies](https://github.com/juce-framework/JUCE/blob/29396c22c93392d6738e021b83196283d6e4d850/LICENSE.md) before distribution. No framework source or compiled plug-in is included here.

The script builds for the local architecture using Unix Makefiles, runs the engine checks and ad-hoc signs both bundles under `Native/build/Zhest_artefacts/Release`. See `Native/build.log` if it fails. No notarization, system-wide installation, publishing or release step is performed.

Quit your DAW. From the same directory run `bash Install.command` and confirm with `y`. The two exact installation paths are below. Move only these bundles out to uninstall. Earlier local builds are moved to dated folders under `~/Library/Application Support/patch34/ZHEST/Backups/`.

- `~/Library/Audio/Plug-Ins/Components/P34 ZHEST.component`
- `~/Library/Audio/Plug-Ins/VST3/P34 ZHEST.vst3`

Restart the host, rescan and look for **P34 ZHEST**. In REAPER, check that the VST search paths include the user folder `~/Library/Audio/Plug-Ins/VST3`. Optional Apple AU validation uses `auval -v aumu Zhst Ptch`. If the component has just been installed and is missing from the registry, log out and back in, then try again.

## Сборка на Маке

**Если у тебя уже есть 0.1.0 или 0.2.0**, закрой DAW и выполни этот блок в Терминале. Подтверди установку клавишей **y** и нажми Enter. Предыдущие версии обоих плагинов сохранятся в `~/Library/Application Support/patch34/ZHEST/Backups/`.

```bash
cd "$HOME/ZHEST-native-mac" &&
git pull --ff-only &&
bash Native/Build.command &&
bash Native/Install.command
```

**Первая установка**

1. Если уже установлены Command Line Tools и работает `clang++`, достаточно добавить [CMake](https://cmake.org/download/). Выбери стабильный **macOS universal .dmg**, перетащи CMake в «Программы» и один раз открой его через Finder. Домашний каталог и системные пути менять не нужно.
2. Для первой сборки вставь блок с `git clone` выше в Терминал. Git скачает только ветку native-mac в папку ZHEST-native-mac в твоём домашнем каталоге. Скрипт сам скачает JUCE и проверит движок на 44,1, 48 и 96 кГц. При успешной сборке откроется папка с AU и VST3. До установки их можно просто удалить.
3. Закрой REAPER и другие DAW. Выполни команду ниже и подтверди установку клавишей **y**, затем Enter. Пароль администратора не нужен.

```bash
bash "$HOME/ZHEST-native-mac/Native/Install.command"
```

4. Запусти REAPER и найди **P34 ZHEST** в FX. Если список не обновился, запусти повторное сканирование новых плагинов. Каждую версию проверяй по очереди в новом проекте.

Если в REAPER видна только версия AU, в Preferences → Plug-ins → VST добавь через Edit path list пользовательскую папку `~/Library/Audio/Plug-Ins/VST3`. Сохрани остальные пути и запусти поиск новых плагинов.

### Как расходуется заряд с версии 0.3.0

У каждого экземпляра есть 180 секунд звучания. В паузах между нотами и на пустых участках проекта заряд сохраняется. Пока звучит хотя бы один голос, включая хвост Release, расход идёт с обычной скоростью. Аккорд расходует столько же, сколько одна нота той же длительности. При нулевом Sustain расход прекращается, когда огибающая дошла до нуля.

Живая игра с клавиатуры при остановленном транспорте и тестовая нота тоже расходуют заряд. Фейдер дорожки находится после инструмента и на расход не влияет. Старые проекты открываются с тем зарядом, который был в них сохранён. [Проверка в REAPER на четырёх дорожках](Checks/0.3.0/README.md).

### Как открыть крышку

Нажми на загнутый правый нижний угол. Под крышкой щёлкни по названию рядом с **CASE**, чтобы сменить корпус. Кнопка **CLOSE** закроет крышку. Выбор сохраняется в проекте отдельно для каждого экземпляра.

| Корпус | Тестовая нота | Перезарядка | Заряд |
| --- | --- | --- | --- |
| Board | Свободная полоса под ручками | Жёлтая кнопка | Лампочка |
| Radio | Свободное место под шкалой | Чёрная кнопка справа от шкалы | Стрелка |
| Tape | Решётка динамика | Чёрная кнопка под красной | Сегменты |

- Три переключателя меняют форму волны, арпеджио и разрядность. Наведи курсор, чтобы увидеть текущий символ. Колесо над первым переключателем меняет скважность импульса.
- Большая ручка задаёт громкость, маленькая регулирует Release. Тяни вверх или вниз, для точной настройки удерживай Shift.
- Под крышкой щёлкай по вариантам или тяни числовые поля вправо и вверх для увеличения значения. Работает и колесо.
- Удерживай красную кнопку на звучащей ноте. Отпусти и проверь, как возвращается строй. Колесо модуляции CC1 и Manual glitch тоже влияют на эффект.
- Когда остаётся меньше 54 секунд, строй начинает плыть. Замени батарейку, пока нота звучит. При полном разряде придётся взять ноту заново.
- Для тестовой ноты хост должен обрабатывать звук на дорожке. Если обработка остановлена, включи воспроизведение.

Если сборка прервалась, для диагностики пригодится файл `~/ZHEST-native-mac/Native/build.log`. Перед отправкой лога можно убрать имя пользователя из путей.

## Engine checks without JUCE or CMake

Run from the repository root on a machine with a C++17 compiler.

```bash
mkdir -p Native/build &&
clang++ -std=c++17 -O2 Native/Tests.cpp -o Native/build/CheckEngineLocal &&
Native/build/CheckEngineLocal
```

The checks cover silence, note lifetimes, four oscillators, voice stealing, mono fallback, battery expiry, recharge and audition. The panel job exercises the editor with synthetic mouse events, saves PNGs and checks a processor state round trip. Compare sound, automation and window behaviour inside the host separately.
