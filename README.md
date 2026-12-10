# EcoLab1

![C89](https://img.shields.io/badge/C-89-blue)
![Eco.Framework](https://img.shields.io/badge/ACOM-Eco.Framework-orange)
![platform](https://img.shields.io/badge/platform-Linux%20%7C%20Raspberry%20Pi%203-lightgrey)

Лабораторные работы по технологии АОМК (Eco.Framework, C89).

| Работа | Задание | Отчет | Версия |
|---|---|---|---|
| 1 | Задание 36: решение систем ОДУ методом Рунге-Кутты 4-го порядка (аналог ode45) | [EcoLab1_report.pdf](https://github.com/Zzzpize/EcoLab1/blob/main/report/EcoLab1_report.pdf) | тег [`lab1`](https://github.com/Zzzpize/EcoLab1/tree/lab1) |
| 2 | Включение и агрегирование компонентов калькулятора | [EcoLab2_report.pdf](https://github.com/Zzzpize/EcoLab1/blob/main/report/EcoLab2_report.pdf) | тег [`lab2`](https://github.com/Zzzpize/EcoLab1/tree/lab2) |
| 3 | События и точки подключения: пошаговая работа методов решения ОДУ | [EcoLab3_report.pdf](https://github.com/Zzzpize/EcoLab1/blob/main/report/EcoLab3_report.pdf) | тег [`lab3`](https://github.com/Zzzpize/EcoLab1/tree/lab3) |
| 4 | Задание 16: менеджер памяти Weighted buddy system, bare-metal на Raspberry Pi 3 (QEMU) | [EcoLab4_report.pdf](https://github.com/Zzzpize/EcoLab1/blob/main/report/EcoLab4_report.pdf) | `main` |

## Компоненты

| Компонент | Что делает | CID |
|---|---|---|
| `Eco.Lab1` | метод Рунге-Кутты 4, интерфейсы калькулятора X и Y, поддерживает агрегирование, события `IEcoLab1Events` | `039232DC-C935-4369-9250-13DC847FF6CC` |
| `Eco.Lab1DP` | метод Дормана-Принса 4(5) с адаптивным шагом, события `IEcoLab1Events` | `AFC67744-F1C3-43AC-891C-A5DA35D14A4A` |
| `Eco.Lab2` | многочлен по схеме Горнера, агрегирует `Eco.Lab1`, события `IEcoLab2Events` и `IEcoLab1Events` | `080C4706-D304-40CC-B958-857BFF251504` |
| `Eco.CalculatorA` | сложение и вычитание (X) | `4828F655-2E45-40E7-8121-EBD220DC360E` |
| `Eco.CalculatorB` | X, поддерживает агрегирование | `AE202E54-3CE5-4550-8996-03BD70C62565` |
| `Eco.CalculatorC` | новая версия A с тем же CID: X и Y | `4828F655-2E45-40E7-8121-EBD220DC360E` |
| `Eco.CalculatorD` | умножение и деление (Y), включает B или A | `3A8E4467-7E82-475C-B4A3-719ED8397E61` |
| `Eco.CalculatorE` | Y, агрегирует B | `872FEF1D-E331-4B87-AD44-D1E7C232C2F0` |

| `Eco.MemoryManager1Lab` | менеджер памяти: взвешенная система двойников (классы 2^k и 3*2^k), режим binary buddy для сравнения | `81589BFE-D0B8-4B11-9452-4BEE623E1838` |

Калькуляторы A-E взяты из учебного курса InsideACOM (репозиторий peerf-eco/Eco.Education).

## Лабораторная работа 4: Weighted buddy system

Компонент `Eco.MemoryManager1Lab` реализует `IEcoMemoryManager1` и `IEcoMemoryAllocator1` и может стать менеджером памяти интерфейсной шины. Свой интерфейс `IEcoBuddyAllocator1` переключает режим (weighted или binary), отдает статистику и проверяет целостность кучи. Алгоритм лежит в `SourceFiles/CEcoBuddyHeap1Lab.c`. Функции libc и Eco.Framework он не вызывает, из фреймворка берутся только типы, поэтому этот же файл собирается под Linux для экспериментов.

| Блок | Делится на |
|---|---|
| 2^k | 3*2^(k-2) + 2^(k-2), например 1024 = 768 + 256 |
| 3*2^k | 2^(k+1) + 2^k, например 768 = 512 + 256 |

Куча 1 МБ, среднее по 5 запускам (`UnitTestFiles/SourceFiles/EcoBuddyExperiment.c`):

| Запросы | Потери weighted | Потери binary | Заполнение weighted | Заполнение binary |
|---|---|---|---|---|
| 1-256 байт | 26.2 % | 36.4 % | 71.3 % | 63.5 % |
| 1-4096 байт | 15.1 % | 25.9 % | 84.9 % | 74.5 % |
| 2^k + 1 | 33.4 % | 50.0 % | 66.4 % | 50.0 % |

Клиент - `MySimpleEcoOS`, ядро для Raspberry Pi 3. Сборка в Linux (нужны `ECO_TOOLCHAIN` с xpack aarch64-none-elf-gcc 13.2.1 и `ECO_FRAMEWORK`):

```
cd Eco.Mutex1Lab/AssemblyFiles/EcoOS/aarch64_gcc_13_2_1 && make -f Makefile TARGET=1 DEBUG=0
cd ../../../../Eco.MemoryManager1Lab/AssemblyFiles/EcoOS/aarch64_gcc_13_2_1 && make -f Makefile TARGET=1 DEBUG=0
cd ../../../../MySimpleEcoOS/AssemblyFiles/EcoOS/aarch64_gcc_13_2_1 && make -f Makefile
./run.sh
```

`run.sh` запускает `qemu-system-aarch64 -M raspi3b`, результаты тестов выводятся на экран и в последовательный порт. Должно получиться `Итого: пройдено 12, провалено 0`.

## Лабораторная работа 3: события и точки подключения

Решатели `Eco.Lab1` и `Eco.Lab1DP` стали подключаемыми объектами: у них есть `IEcoConnectionPointContainer` и точка подключения для исходящего интерфейса `IEcoLab1Events`. Интерфейс общий, поэтому один приемник может слушать любой решатель.

| Событие | Когда |
|---|---|
| `OnSolveStarted` | начало решения: метод, отрезок, начальный шаг, `y0` |
| `OnStep` | принятый шаг: номер, `t`, `h`, `y`; выходной `isStop` останавливает решение (код 1002) |
| `OnStepRejected` | шаг отклонен по оценке ошибки (только Дорман-Принс) |
| `OnSolveFinished` | итог: шаги, вызовы правой части, код завершения |

У `Eco.Lab2` свой интерфейс `IEcoLab2Events` для шагов схемы Горнера (`OnHornerStarted`, `OnHornerStep`, `OnHornerFinished`) и контейнер с двумя точками: своей и точкой агрегированного `Eco.Lab1`.

```mermaid
flowchart LR
    RK["Eco.Lab1 (RK4)"]
    DP["Eco.Lab1DP (Дорман-Принс)"]
    subgraph Client["Клиент EcoLab1"]
        T["трасса"]
        S["статистика"]
        D["детектор нуля y1"]
    end
    RK -. "IEcoLab1Events" .-> T
    RK -.-> S
    DP -.-> T
    DP -.-> S
    DP -.-> D
```

Подписка, как в лекции:

```c
pIMath->pVTbl->QueryInterface(pIMath, &IID_IEcoConnectionPointContainer, (void**) &pICPC);
pICPC->pVTbl->FindConnectionPoint(pICPC, &IID_IEcoLab1Events, &pICP);
pICP->pVTbl->Advise(pICP, (IEcoUnknown*)pSink, &cookie);
...
pICP->pVTbl->Unadvise(pICP, cookie);
```

Приемники лежат в клиентах (`UnitTestFiles`): `CEcoLab1Sink` (трасса, статистика, детектор смены знака, который останавливает решение, как `Events` в ode45) и `CEcoLab2Sink`, реализующий сразу `IEcoLab2Events` и `IEcoLab1Events`.

Список подключений хранится в компоненте `Eco.List1` из Eco.Framework. Клиент регистрирует его в шине; если не зарегистрировать, компоненты работают как раньше, только без событий:

```c
pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoList1, (IEcoUnknown*)GetIEcoComponentFactoryPtr_53884AFC93C448ECAA929C8D3A562281);
```

## Лабораторная работа 2: включение и агрегирование

```mermaid
flowchart LR
    Client["Клиент"]

    subgraph Lab2["Eco.Lab2"]
        L2["IEcoLab2"]
        subgraph Lab1["Eco.Lab1 (агрегирован)"]
            M["IEcoAdvancedMath"]
            Y1["IEcoCalculatorY"]
            subgraph B1["B (агрегирован)"]
                X1["IEcoCalculatorX"]
            end
            E1["E (включен)"]
        end
        A2["A (включен)"]
        D2["D (включен)"]
    end

    Client --> L2
    Client --> M
    Client --> X1
    Client --> Y1
    Y1 -. "вызовы" .-> E1
    L2 -. "Addition" .-> A2
    L2 -. "Multiplication" .-> D2
```

| Где | Прием | Что получается |
|---|---|---|
| Eco.Lab1 -> B | агрегирование | клиент получает `IEcoCalculatorX` компонента B напрямую |
| Eco.Lab1 -> E (или D) | включение | у Eco.Lab1 своя таблица `IEcoCalculatorY`, вызовы передаются внутреннему компоненту, деление на ноль перехватывается |
| Eco.Lab2 -> Eco.Lab1 | агрегирование | через Eco.Lab2 доступны `IEcoAdvancedMath`, X и Y; X идет через два уровня агрегирования |
| Eco.Lab2 -> A, D | включение | Eco.Lab2 сам является клиентом A и D в методе `Horner` |
| C вместо A | замена компонента | сборка `EcoLab2C`: тот же CID, код Eco.Lab2 не меняется |

Все интерфейсы одного компонента возвращают один и тот же `IEcoUnknown` и работают с одним счетчиком ссылок, это проверяется в тестах.

Пример из клиента:

```c
IEcoCalculatorX* pIX = 0;
result = pIEcoLab1->pVTbl->QueryInterface(pIEcoLab1, &IID_IEcoCalculatorX, (void**) &pIX);
c = pIX->pVTbl->Addition(pIX, 3, 5);
```

## Лабораторная работа 1: решение систем ОДУ

Интерфейс `IEcoAdvancedMath` (`Eco.Lab1/SharedFiles/IEcoAdvancedMath.h`):

- `Step`, `Stepf`, `Stepl` - один шаг метода для `double`, `float`, `long double`
- `Solve`, `Solvef`, `Solvel` - решение на отрезке от `t0` до `t1`

Правая часть системы передается как указатель на функцию `f(ctx, t, y, dydt, n)`. Массивы под результат выделяет клиент. Внутри компонентов стандартная библиотека не используется, память берется через `IEcoMemoryAllocator1`.

Осциллятор на отрезке [0, 10], точность около 1e-9:

| Метод | Шагов | Вызовов правой части |
|---|---|---|
| Рунге-Кутта 4 | 1000 | 4000 |
| Дорман-Принс | 214 | 1345 |
| scipy RK45 | 204 | 1280 |

`Eco.Lab1/UnitTestFiles/reference.py` считает эталон для нелинейных задач через `scipy.integrate.solve_ivp`.

## Сборка под Linux

Нужны переменные окружения `ECO_FRAMEWORK` и `ECO_TOOLCHAIN`, а в Eco.Framework - собранный `Eco.List1`. Порядок важен: сначала внутренние компоненты, потом внешние.

```
for d in Eco.CalculatorA Eco.CalculatorB Eco.CalculatorC Eco.CalculatorD Eco.CalculatorE Eco.Lab1DP Eco.Lab1 Eco.Lab2; do
    (cd $d/AssemblyFiles/Linux/gcc_v132 && make -f Makefile TARGET=1 DEBUG=0 ARCH=x86_64)
done

cd Eco.Lab1/AssemblyFiles/Linux/gcc_v132
make clean -f MakefileExe TARGET=1 DEBUG=0 ARCH=x86_64
make -f MakefileExe TARGET=1 DEBUG=0 ARCH=x86_64

cd ../../../../Eco.Lab2/AssemblyFiles/Linux/gcc_v132
make clean -f MakefileExe TARGET=1 DEBUG=0 ARCH=x86_64
make -f MakefileExe TARGET=1 DEBUG=0 ARCH=x86_64
make clean -f MakefileExe TARGET=1 DEBUG=0 ARCH=x86_64 OUT_NAME=EcoLab2C
make -f MakefileExe TARGET=1 DEBUG=0 ARCH=x86_64 OUT_NAME=EcoLab2C CALC_A=Eco.CalculatorC
```

`make clean` для клиента нужен, если менялся код компонентов: MakefileExe сам не видит, что библиотеки обновились.

Для Windows, Mac и EcoOS файлы сборки лежат в соседних папках `AssemblyFiles`.

## Запуск

| Программа | Что проверяет | Проверок |
|---|---|---|
| `Eco.Lab1/BuildFiles/Linux/x86_64/StaticRelease/EcoLab1` | методы ОДУ, калькулятор через Eco.Lab1, правила QueryInterface, счетчики ссылок, A, B, D, E по отдельности, точки подключения и события многие ко многим | 86 |
| `Eco.Lab2/BuildFiles/Linux/x86_64/StaticRelease/EcoLab2` | Горнер, агрегированный Eco.Lab1, правила QueryInterface, общий счетчик, компонент A, контейнер с двумя точками и события | 37 |
| `Eco.Lab2/BuildFiles/Linux/x86_64/StaticRelease/EcoLab2C` | то же, но с компонентом C вместо A | 37 |

`EcoLab1` при запуске показывает меню: `1` - тесты, `2` - калькулятор для ОДУ, `3` - демонстрация событий, `0` - выход. Только тесты:

```
printf '1\n0\n' | ./EcoLab1
```
