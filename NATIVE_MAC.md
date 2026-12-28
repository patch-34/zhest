# ZHEST Native 0.1.0 · AU + VST3 for macOS

Experimental C++17 port of ZHEST (Battery) 1.2.4 in the `native-mac` branch. The JSFX and its ReaPack installation are independent. This is a local development build. The 16 sound controls have a compact test panel. The three illustrated cases are still exclusive to the JSFX.

[Инструкция по-русски](#сборка-на-маке)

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

Restart the host, rescan and look for **P34 ZHEST**. Optional Apple AU validation uses `auval -v aumu Zhst Ptch`. If the component has just been installed and is missing from the registry, log out and back in, then try again.

## Сборка на Маке

1. Если уже установлены Command Line Tools и работает `clang++`, достаточно добавить [CMake](https://cmake.org/download/). Выбери стабильный **macOS universal .dmg**, перетащи CMake в «Программы» и один раз открой его через Finder. Домашний каталог и системные пути менять не нужно.
2. Для первой сборки вставь блок с `git clone` выше в Терминал. Git скачает только ветку native-mac в папку ZHEST-native-mac в твоём домашнем каталоге. Скрипт сам скачает JUCE и проверит движок на 44,1, 48 и 96 кГц. При успешной сборке откроется папка с AU и VST3. До установки их можно просто удалить.
3. Закрой REAPER и другие DAW. Выполни команду ниже и подтверди установку клавишей **y**, затем Enter. Пароль администратора не нужен.

```bash
bash "$HOME/ZHEST-native-mac/Native/Install.command"
```

4. Запусти REAPER и найди **P34 ZHEST** в FX. Если список не обновился, запусти повторное сканирование новых плагинов. Каждую версию проверяй по очереди в новом проекте.

### Первая проверка

- Запусти воспроизведение с включённым звуком на дорожке. Нажми **Play note**. Тестовая нота длится 0,8 секунды плюс Release. Если хост приостановил обработку, возобнови её или подай MIDI на дорожку.
- Удерживай MIDI-ноту и нажми **Hold for glitch**. Отпусти кнопку и проверь возврат высоты. Колесо модуляции CC1 и Manual glitch тоже влияют на этот эффект.
- При оставшемся заряде меньше 54 секунд строй начинает плыть. Нажми **Recharge** на звучащей ноте. Голос должен вернуться в строй без повторной атаки.
- При нулевом заряде инструмент замолкает. После **Recharge** возьми ноту заново. У каждого экземпляра свой заряд, он сохраняется вместе с настройками проекта. При офлайн-рендере расход идёт по отсчётам.
- Сравни AU и VST3 на одном MIDI-фрагменте. Старые проекты с JSFX не превращаются автоматически в проекты с новым плагином. Для сравнения звука начни с одинаковых параметров и полной батарейки.

### Обновление

```bash
cd "$HOME/ZHEST-native-mac" &&
git pull --ff-only &&
bash Native/Build.command
```

После успешной сборки повтори установку. Если сборка прервалась, для диагностики пригодится файл `~/ZHEST-native-mac/Native/build.log`. Перед отправкой лога можно убрать имя пользователя из путей.

## Engine checks without JUCE or CMake

Run from the repository root on a machine with a C++17 compiler.

```bash
mkdir -p Native/build &&
clang++ -std=c++17 -O2 Native/Tests.cpp -o Native/build/CheckEngineLocal &&
Native/build/CheckEngineLocal
```

The checks cover silence, note lifetimes, four oscillators, voice stealing, mono fallback, battery expiry, recharge and audition. They do not prove sample identity with JSFX, host state recall, or UI behaviour. Those require separate DAW tests.
