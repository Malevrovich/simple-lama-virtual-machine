# Lama Bytecode Analyzer

[Статический анализатор](lama-bytecode-analyzer/) байткода [Lama](https://github.com/Malevrovich/Lama/tree/256929d308cea21fc76905767723a32fd8adf5c8) на C++20.
Принимает один файл `.bc` и считает вхождения одиночных инструкций
и соседних пар в достижимом коде.

## Быстрый запуск

Оба варианта используют один [Docker-образ для Linux x86-64](.devcontainer/Dockerfile).
Запустите Docker и выберите удобный способ.

### Из терминала без VS Code

Выполните из корня репозитория на хосте (Linux или macOS).

```bash
bash .devcontainer/setup.sh --host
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
и выполните **Dev Containers: Reopen in Container**. Git подготовит подмодуль
на хосте. [Скрипт настройки](.devcontainer/setup.sh) установит `lamac` и
создаст базы команд clangd в контейнере. Для обновления баз выполните `make tooling`.

## Анализ байткода (ДЗ3)

Из корня проекта в контейнере соберите анализатор и запустите его на
[Sort.lama](https://github.com/Malevrovich/Lama/blob/256929d308cea21fc76905767723a32fd8adf5c8/performance/Sort.lama).

```bash
make lama-bytecode-analyzer
(cd build/clang18 && lamac -b ../../Lama/performance/Sort.lama)
./build/clang18/lama-bytecode-analyzer build/clang18/Sort.bc
```

В выводе `13  CONST 1 | ELEM` означает 13 вхождений пары `CONST 1` и `ELEM`.
Пары могут перекрываться. Метка перед второй инструкцией разрывает пару.
После `CALL` и `CALLC` анализатор ставит метку на адрес возврата.
Результат отсортирован по убыванию частоты, при равенстве — по байтам
инструкций вместе с операндами.

Секция кода без `EOF` должна быть меньше 4 ГиБ. В сообщениях об ошибках
`code+N` означает смещение в байтах от начала секции.

<details>
<summary><strong>Автономная сборка через CMake</strong></summary>

Нужны CMake 3.26+, C++20 с `<format>`, `mmap` и Boost 1.81+ с конфигурацией
для CMake. В контейнере Boost уже есть. На macOS установите его через
`brew install boost`, на Ubuntu 24.04 — через `apt install libboost-dev`.
При первой настройке CMake загрузит `magic_enum`. Для сборки без сети
передайте `-DFETCHCONTENT_SOURCE_DIR_MAGIC_ENUM=/path/to/magic_enum`.

```bash
cmake -S lama-bytecode-analyzer -B build/clang18-standalone -DCMAKE_BUILD_TYPE=Release
cmake --build build/clang18-standalone
./build/clang18-standalone/lama-bytecode-analyzer corpus/bytecode/external-global.bc
```

</details>

## Потребление памяти на файлах по 2 ГиБ

В каждом файле одна функция без переходов. [Генератор](lama-bytecode-analyzer/benchmark/src/generate.cpp)
циклически меняет второй операнд `TAG 0 n`. Чем короче период, тем больше повторов.
Одиночные инструкции и пары считаем вместе. Повтор — каждое вхождение
той же последовательности с теми же операндами после первого.

| Доля повторов | Уникальных последовательностей | Пиковый RSS |
| ---: | ---: | ---: |
| 0% | 477 218 583 | 13,94 ГиБ |
| 55% | 214 748 362 | 9,53 ГиБ |
| 90% | 47 721 858 | 4,38 ГиБ |
| 99% | 4 772 186 | 2,72 ГиБ |

На Apple M3 Pro под macOS каждый файл обработали один раз в Release.
Замер включает сортировку и вывод. В RSS входят резидентные страницы файла.

<details>
<summary><strong>Как повторить замер</strong></summary>

Команды для macOS запускайте из корня проекта. Задайте `p` равным 0, 55, 90 или 99.
Если файл уже создан, пропустите генерацию.

```bash
cmake -S lama-bytecode-analyzer -B build/analyzer -DCMAKE_BUILD_TYPE=Release
cmake --build build/analyzer --target lama-bytecode-analyzer generate-benchmark-bytecode
mkdir -p build/benchmark

p=99
./build/analyzer/generate-benchmark-bytecode "$p" "build/benchmark/repeat-$p.bc"
/usr/bin/time -l ./build/analyzer/lama-bytecode-analyzer "build/benchmark/repeat-$p.bc" | wc -l
```

`wc -l` покажет число уникальных последовательностей, `maximum resident set size` —
пиковый RSS в байтах. В Linux используйте GNU `/usr/bin/time -v`, там RSS указан в КиБ.

</details>
