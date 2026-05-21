# Tape sorter

Консольное приложение сортирует бинарную ленту из `int32_t` по возрастанию и
записывает результат в выходной файл-ленту.

## Сборка

```bash
cmake -S . -B build
cmake --build build
```

## Запуск

```bash
./build/tape_sorter <input_file> <output_file> [ram_limit_bytes] [delay_config]
```

Пример:

```bash
./build/tape_sorter input.bin output.bin 1024 delays.conf
```

`ram_limit_bytes` должен вмещать хотя бы один `int32_t`. Если не передать лимит
и конфиг, используется лимит `1048576` байт и файл `delays.conf`.

## Конфигурация задержек

Формат простой: одна строка - тип задержки и значение в миллисекундах.

```text
read 0
write 0
move_forward 0
move_back 0
rewind 0
```

Также поддерживаются ключи `read_delay`, `write_delay`, `move_f_delay`,
`move_b_delay`, `rewind_delay`.
