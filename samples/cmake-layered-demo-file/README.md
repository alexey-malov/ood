# Счётчик принятых попыток между запусками

Учебный проект на CMake 3.19+ и C++17. `main.cpp` создаёт `FileAttemptRepository` и передаёт его прикладному сервису через `AttemptRepository`. Сервис проверяет решение по доменному правилу и добавляет принятую попытку к счётчику.

## Сборка и архитектурный тест

```sh
cmake -S . -B build
cmake --build build
cmake -E chdir build ctest --output-on-failure
```

В CTest зарегистрирован тест `architecture`. Он сравнивает прямые зависимости сборки каждой цели со списком разрешений в `check-architecture.cmake`.

| Цель | Разрешённые прямые зависимости |
|---|---|
| `app` | `console`, `application`, `storage` |
| `console` | `application` |
| `application` | `domain` |
| `domain` | Пустой список |
| `storage` | `application` |

## Демонстрация сохранения счётчика

Выполните команды из каталога проекта. `lecture-run` должен быть новым каталогом, чтобы счёт начинался с нуля.

```sh
cmake -E make_directory build/lecture-run
cmake -E chdir build/lecture-run ../app "first solution"
cmake -E chdir build/lecture-run ../app "second solution"
cmake -E chdir build/lecture-run ../app ""
```

| Запуск | Вывод | Код завершения |
|---|---|---|
| Первое решение | `Attempts: 1` | `0` |
| Второе решение | `Attempts: 2` | `0` |
| Пустое решение | `Attempts: 2` | `1`, решение отклонено |

Каждая команда запускает отдельный процесс. Общий файл счётчика — `build/lecture-run/attempts.txt`. Репозиторий рассчитан на последовательные запуски. С многоконфигурационным генератором, например Visual Studio, используйте `--config Debug` при сборке, `-C Debug` при запуске CTest и `../Debug/app.exe` вместо `../app`.

## Сверка с прогнозом

- В `storage` добавлены заголовок и реализация `FileAttemptRepository`. Цель `storage` компилирует новый `.cpp`.
- В `main.cpp` точка сборки выбирает файловый репозиторий и передаёт его сервису.

Чтобы дополнительно показать провал архитектурного теста, добавьте в конец `CMakeLists.txt` строку `target_link_libraries(console PRIVATE storage)`. После повторной конфигурации и сборки CTest выдаст `Forbidden dependency: console -> storage`.
