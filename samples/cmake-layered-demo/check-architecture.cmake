# CTest запускает этот файл отдельно через cmake -P. Указываем версию
# CMake и политики для этого запуска.
cmake_minimum_required(VERSION 3.19)

# Список разрешённых прямых зависимостей для каждой цели.
# Пустой список запрещает цели зависеть от других целей проекта.
set(allowed_app console application storage)
set(allowed_console application)
set(allowed_application domain)
set(allowed_domain "")
set(allowed_storage application)

# CMake формирует файл GRAPH_FILE при генерации файлов сборки.
# checked_targets перечисляет цели. В actual_<цель> записаны её прямые
# зависимости сборки и интерфейса.
include("${GRAPH_FILE}")
foreach(target IN LISTS checked_targets)
    # Для target=console здесь проверяем, задан ли список allowed_console.
    # SEND_ERROR помечает тест как проваленный, но проверка остальных целей продолжается.
    if(NOT DEFINED allowed_${target})
        message(SEND_ERROR "Missing architecture rule for target: ${target}")
        continue()
    endif()

    # Для console берём список actual_console. Одна связь может попасть
    # в него дважды, если она нужна самой цели и передаётся её потребителям.
    set(dependencies ${actual_${target}})
    list(REMOVE_DUPLICATES dependencies)
    foreach(dependency IN LISTS dependencies)
        # CMake добавляет метки ::@ для зависимостей, объявленных в другом
        # каталоге. Они задают область поиска цели, поэтому пропускаем их.
        if(dependency MATCHES "^::@")
            continue()
        endif()
        # Любая фактическая связь за пределами списка считается нарушением.
        if(NOT dependency IN_LIST allowed_${target})
            message(SEND_ERROR "Forbidden dependency: ${target} -> ${dependency}")
        endif()
    endforeach()
endforeach()
