# Simple Lama Virtual Machine

Итеративный интерпретатор байткода [Lama][lama] на C++20 для ДЗ2 по курсу
«Виртуальные машины». ВМ исполняет файлы `.bc`, которые создаёт `lamac -b`.

## Быстрый запуск

Оба варианта используют один [Docker-образ для Linux x86-64](.devcontainer/Dockerfile).
Запустите Docker и выберите удобный способ.

### Из терминала без VS Code

Выполните из корня репозитория на хосте (Linux или macOS).

```bash
git submodule update --init --recursive
docker build --platform linux/amd64 \
  --build-arg USER_UID="$(id -u)" --build-arg USER_GID="$(id -g)" \
  -t simple-lama-vm:dev .devcontainer
docker run --rm -it --platform linux/amd64 \
  -v "$PWD:/workspaces/simple-lama-virtual-machine" simple-lama-vm:dev bash
```

В открывшейся оболочке контейнера соберите и установите компилятор Lama.

```bash
make lama
```

После `exit` Docker удалит контейнер. Исходники и каталог `build/` останутся
на хосте. Для следующего запуска повторите `docker run` и `make lama`.

### Через VS Code

Установите расширение **Dev Containers**, откройте корень репозитория
и выполните **Dev Containers: Reopen in Container**. [Скрипт настройки](.devcontainer/setup.sh)
загрузит подмодуль и установит компилятор Lama автоматически.

### Запуск программы

Дальше все команды выполняются в Bash из корня проекта внутри контейнера.

```bash
make run FILE=corpus/examples/11-recursion/Recursion.lama
make run-bc FILE=corpus/examples/11-recursion/Recursion.bc
```

Первая команда собирает ВМ, компилирует [пример с факториалом](corpus/examples/11-recursion/Recursion.lama)
и сохраняет `Recursion.bc` рядом с исходником. Вторая запускает готовый
байткод. В обоих случаях программа печатает `1` и `24` на отдельных строках.

По умолчанию `make` собирает отладочную версию в `build/clang18/`.
Чтобы запустить тот же файл с оптимизациями, соберите Release.

```bash
make PRESET=clang18-release
./build/clang18-release/simple-lama-virtual-machine corpus/examples/11-recursion/Recursion.bc
```

При прямом запуске можно передать пути поиска модулей и аргументы программы.

```text
simple-lama-virtual-machine [-I DIR]... <module.bc> [args...]
```

Пути `-I` указывайте перед главным модулем. ВМ ищет зависимости рядом
с главным файлом, затем в каталогах `-I` слева направо. В `sysargs` попадают
путь к главному `.bc` и все аргументы после него, включая пустые строки.
Например, при запуске с `-I lib ./Main.bc one "two words"` в `sysargs`
будут три строки — `./Main.bc`, `one` и `two words`.

## Производительность

[Sort.lama][sort] строит список чисел от 10 000 до 1 и сортирует его
пузырьком. На этом примере наша ВМ завершила работу **в 6,41 раза быстрее**
рекурсивного интерпретатора `lamac -i`. Штатная ВМ на C справилась
в 2,16 раза быстрее нашей.

| Интерпретатор | 1 000 элементов | 10 000 элементов | Ускорение на 10 000 |
| --- | ---: | ---: | ---: |
| **Simple Lama Virtual Machine (C++20)** | **0,813 с** | **76,70 с** | **6,41×** |
| `lamavm` · штатная ВМ (C) | 0,399 с | 35,48 с | 13,86× |
| `lamac -s` · стековый интерпретатор (OCaml) | 1,766 с | 168,72 с | 2,91× |
| `lamac -i` · рекурсивный интерпретатор AST (OCaml) | 4,010 с | 491,73 с | 1,00× |

Для 1 000 элементов указана медиана пяти запусков, для 10 000 — время
одного запуска. В коротком варианте изменён только аргумент `generate`.
Ускорение рассчитано делением времени `lamac -i` на время соответствующего
интерпретатора до округления.

Измеряли время от старта процесса до завершения. Обе ВМ исполняли один
заранее собранный `.bc` для каждого размера списка. Время `lamac -i` и `-s`
включает разбор исходника, а у `-s` ещё и перевод в стековые инструкции.
Программа не печатает отсортированный список, поэтому при замере
проверялся только код завершения.

Замер от 20 декабря 2026 года на Apple M3 Pro в Colima с Rosetta
(Linux x86-64). ВМ `673b085`, [Lama `256929d`][lama], OCaml 4.14.4.
Обе ВМ собраны Clang 18.1.3 с `-O3` и одним архивом `runtime.a`.

<details>
<summary><strong>Как повторить замер</strong></summary>

Для полного прогона задайте `n=10000` и `runs=1`. На этой машине четыре
последовательных запуска заняли около 13 минут. Сборка и компиляция
байткода выполняются до запуска таймера.

```bash
(
  set -e
  n=1000
  runs=5
  d=$(mktemp -d)
  trap 'rm -rf -- "$d"' EXIT

  make -C Lama/virtual_machine CC=clang-18 BUILD_DIR="$d/cvm" TARGET="$d/lamavm"
  cmake -S . --preset clang18-release -B "$d/build" \
    -DBUILD_TESTING=OFF -DLAMA_RUNTIME_ARCHIVE="$d/cvm/runtime/runtime.a"
  cmake --build "$d/build"

  mkdir "$d/$n"
  sed "s/generate (10000)/generate ($n)/" Lama/performance/Sort.lama > "$d/$n/Sort.lama"
  cd "$d/$n"
  lamac -b Sort.lama
  python3 - "$runs" <<'PY'
import sys
from statistics import median
from subprocess import DEVNULL, run
from timeit import repeat

for cmd in ("lamac -i Sort.lama", "lamac -s Sort.lama",
            "../build/simple-lama-virtual-machine Sort.bc", "../lamavm Sort.bc"):
    args = cmd.split()
    times = repeat(lambda: run(args, stdin=DEVNULL, check=True),
                   number=1, repeat=int(sys.argv[1]))
    print(cmd, f"{median(times):.3f} с", flush=True)
PY
)
```

</details>

## Проверки

```bash
make test PRESET=clang18-release
make test-lama-regressions PRESET=clang18-release
```

`make test` сравнивает вывод и коды завершения с [40 снимками](corpus/)
`*.vm.t`. После просмотра изменений их можно принять командой
`make update-goldens PRESET=clang18-release`. Используйте тот же пресет,
с которым запускались проверки.

`make test-lama-regressions` запускает нашу ВМ на эталонах из подмодуля
Lama. Совпадают 32 из 32 проверок стандартной библиотеки и 76 из 78
основных проверок. В `test054` и `test110` компилятор отклоняет косвенное
присваивание и не создаёт `.bc`. Обе ВМ возвращают 1. Отличается текст
сообщения об отсутствующем файле, поэтому команда завершается с ошибкой.

[lama]: https://github.com/Malevrovich/Lama/tree/256929d308cea21fc76905767723a32fd8adf5c8
[sort]: https://github.com/Malevrovich/Lama/blob/256929d308cea21fc76905767723a32fd8adf5c8/performance/Sort.lama
