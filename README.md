# Zero-copy передача файла

## Сервер

Компиляция:
```bash
g++ -std=c++17 receiver.cpp -o receiver.exe -lws2_32
```

Запуск:
```bash
receiver.exe
```

## Клиент

Компиляция:
```bash
g++ -std=c++17 sender.cpp -o sender.exe -lws2_32 -lmswsock
```

Запуск:
```bash
sender.exe output.txt input.txt
```
