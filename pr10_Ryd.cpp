// pr10_Ryd.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
#include <conio.h>
#include <math.h>
#include <windows.h>

#define MAX_LOGS 100
#define MAX_TEXT 128
//Структура записи журнала событий
struct LogRecord {
    DWORD threadId; // Идентификатор потока, который создает запись
    int priority; // Приоритет потока, который создает запись
    DWORD tick; // Количество миллисекунд с момента запуска системы
    char message[MAX_TEXT]; // Сообщение
};

//Структура Журнала событий
struct LogBuffer {
    LogRecord records[MAX_LOGS]; // Записи лога
    LONG index; // Следующий свободный индекс
    CRITICAL_SECTION cs; //критическая секция
};
LogBuffer logbuf; //буфер
DWORD WINAPI Logger(LPVOID param) {
    const char* messages[] = {
        "First Message",
        "Second Message",
        "Third Message",
        "Fourth Message",
        "Fifth Message"
    };

    while (logbuf.index < MAX_LOGS) {
        LogRecord logrec;

        // Формируем запись
        logrec.threadId = GetCurrentThreadId();
        logrec.priority = GetThreadPriority(GetCurrentThread());
        logrec.tick = GetTickCount();

        // Выбираем случайное сообщение
        int msgIndex = rand() % 5;
        strcpy_s(logrec.message, messages[msgIndex]);

        // Входим в критическую секцию
        EnterCriticalSection(&logbuf.cs);

        // Записываем в буфер
        if (logbuf.index < MAX_LOGS) {
            logbuf.records[logbuf.index] = logrec;
            logbuf.index++;
        }

        // Выходим из критической секции
        LeaveCriticalSection(&logbuf.cs);
        Sleep(100);
    }

    return 0;
}

// Поток наблюдателя
DWORD WINAPI Looker(LPVOID param) {
    Sleep(100); // Начальная задержка
    std::cout << "Observer thread started!\n";

    while (logbuf.index < MAX_LOGS) {
        // Входим в критическую секцию
        EnterCriticalSection(&logbuf.cs);

        // Читаем последние 5 записей
        std::cout << "Last 5 log entries:\n";

        int count = 0;
        for (int i = logbuf.index - 1; i >= 0 && count < 5; i--) {
            std::cout << logbuf.records[i].message
                << "   ID: " << logbuf.records[i].threadId
                << "     Time: " << logbuf.records[i].tick
                << " ms\n";
            count++;
        }

        // Выходим из критической секции
        LeaveCriticalSection(&logbuf.cs);

        Sleep(100); 
    }

    return 0; // ← только здесь!
}

int main() {
    setlocale(0, "rus");

    // Инициализация критической секции
    InitializeCriticalSection(&logbuf.cs);
    logbuf.index = 0;

    // Инициализация генератора случайных чисел
    srand(GetTickCount());

    // Параметры для потоков
    int params[3] = { 1, 2, 3 };

    // Создаем потоки
    HANDLE threads[4];
    DWORD threadIDs[4];

    // Создаем логгеры
    for (int i = 0; i < 3; i++) {
        threads[i] = CreateThread(NULL, 0, Logger, &params[i], 0, &threadIDs[i]);
        if (!threads[i]) {
            std::cerr << "Error creating thread " << i << std::endl;
            return 1;
        }
    }

    // Создаем наблюдателя
    threads[3] = CreateThread(NULL, 0, Looker, NULL, 0, &threadIDs[3]);
    if (!threads[3]) {
        std::cerr << "Error creating observer thread" << std::endl;
        return 1;
    }

    // Устанавливаем приоритеты
    SetThreadPriority(threads[0], THREAD_PRIORITY_HIGHEST);     // T1
    SetThreadPriority(threads[1], THREAD_PRIORITY_NORMAL);      // T2
    SetThreadPriority(threads[2], THREAD_PRIORITY_BELOW_NORMAL); // T3
    SetThreadPriority(threads[3], THREAD_PRIORITY_LOWEST);      // T4

    // Ждем завершения всех потоков
    WaitForMultipleObjects(4, threads, TRUE, INFINITE);


    // Выводим финальную статистику
    std::cout << "\nPROGRAM COMPLETED\n";
    std::cout << "STATISTICS\n";
    std::cout << "Total records: " << logbuf.index << std::endl;

    // Подсчитываем записи по потокам
    int counts[3] = { 0 };
    for (int i = 0; i < logbuf.index; i++) {
        for (int j = 0; j < 3; j++) {
            if (logbuf.records[i].threadId == threadIDs[j]) {
                counts[j]++;
                break;
            }
        }
    }

    std::cout << "\nRecord distribution by thread:\n";
    std::cout << "T1 (HIGHEST): " << counts[0] << " records\n";
    std::cout << "T2 (NORMAL): " << counts[1] << " records\n";
    std::cout << "T3 (BELOW_NORMAL): " << counts[2] << " records\n";

    // Закрываем дескрипторы
    for (int i = 0; i < 4; i++) {
        CloseHandle(threads[i]);
    }

    // Удаляем критическую секцию
    DeleteCriticalSection(&logbuf.cs);

    return 0;
}
