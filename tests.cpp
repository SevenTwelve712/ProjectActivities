#include "tests.hpp"
#include "caches.hpp" 
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

// 1. Тип 1: все 100 файлов выбираются с одинаковой вероятностью
std::vector<int> generateUniformSequence(int length) {
    std::vector<int> seq;
    seq.reserve(length); // заранее выделяем память под 100 000 элементов

    for (int i = 0; i < length; i++) {
        int fileId = 1 + rand() % TOTAL_FILES; // случайное число от 1 до 100
        seq.push_back(fileId);
    }
    return seq;
}

// 2. Тип 2: в 75% случаев файлы 1..10, в 25% случаев файлы 11..100
std::vector<int> generateHotColdSequence(int length) {
    std::vector<int> seq;
    seq.reserve(length);

    for (int i = 0; i < length; i++) {
        int chance = rand() % 100; // число от 0 до 99 
        int fileId;

        if (chance < 75) {

            fileId = 1 + rand() % 10;
        } else {
            fileId = 11 + rand() % 90;
        }
        seq.push_back(fileId);
    }
    return seq;
}

// 3. Прогон последовательности через FIFO
RunStats testFIFO(const std::vector<int>& requests, size_t cacheSize) {
    Caches::FIFOCache cache(cacheSize); // перед прогоном кэш пуст
    int hits = 0;
    long long totalTime = 0;

    for (size_t i = 0; i < requests.size(); i++) {
        bool isHit = cache.get_file(requests[i]);
        if (isHit) {
            hits++;
            totalTime += HIT_TIME_MS;
        } else {
            totalTime += MISS_TIME_MS;
        }
    }

    RunStats result;
    result.hitPercent = (double)hits / requests.size() * 100.0;
    result.avgTimeMs = (double)totalTime / requests.size();
    return result;
}

// 4. Прогон последовательности через LRU
RunStats testLRU(const std::vector<int>& requests, size_t cacheSize) {
    Caches::LRUCache cache(cacheSize); // перед прогоном кэш пуст
    int hits = 0;
    long long totalTime = 0;

    for (size_t i = 0; i < requests.size(); i++) {
        bool isHit = cache.get_file(requests[i]);
        if (isHit) {
            hits++;
            totalTime += HIT_TIME_MS;
        } else {
            totalTime += MISS_TIME_MS;
        }
    }

    RunStats result;
    result.hitPercent = (double)hits / requests.size() * 100.0;
    result.avgTimeMs = (double)totalTime / requests.size();
    return result;
}

// 5. Демонстрация работы FIFO и LRU на короткой последовательности
void runShortDemo() {
    std::vector<int> shortSeq = {1, 2, 3, 1, 4, 1, 5, 1};
    size_t demoCapacity = 3;

    std::cout << "=== ДЕМОНСТРАЦИЯ НА КОРОТКОЙ ПОСЛЕДОВАТЕЛЬНОСТИ ===\n";
    std::cout << "Запросы: 1, 2, 3, 1, 4, 1, 5, 1 | Размер кэша: " << demoCapacity << "\n\n";

    // Пошаговый разбор FIFO
    std::cout << "--- Алгоритм FIFO ---\n";
    Caches::FIFOCache fifo(demoCapacity);
    for (size_t i = 0; i < shortSeq.size(); i++) {
        int file = shortSeq[i];
        bool hit = fifo.get_file(file);
        std::cout << "Шаг " << (i + 1) << " | Запрос файла " << file << " -> "
                  << (hit ? "ПОПАДАНИЕ ( 1 мс)" : "ПРОМАХ    (20 мс)") << "\n";
    }
    RunStats fifoStats = testFIFO(shortSeq, demoCapacity);
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Итог FIFO: без загрузки = " << fifoStats.hitPercent
              << "%, ср. время = " << fifoStats.avgTimeMs << " мс\n\n";

    // Пошаговый разбор LRU
    std::cout << "--- Алгоритм LRU ---\n";
    Caches::LRUCache lru(demoCapacity);
    for (size_t i = 0; i < shortSeq.size(); i++) {
        int file = shortSeq[i];
        bool hit = lru.get_file(file);
        std::cout << "Шаг " << (i + 1) << " | Запрос файла " << file << " -> "
                  << (hit ? "ПОПАДАНИЕ ( 1 мс)" : "ПРОМАХ    (20 мс)") << "\n";
    }
    RunStats lruStats = testLRU(shortSeq, demoCapacity);
    std::cout << "Итог LRU:  без загрузки = " << lruStats.hitPercent
              << "%, ср. время = " << lruStats.avgTimeMs << " мс\n\n";
}

// 6. Основной эксперимент на 12 сочетаний
void runFullExperiment() {
    size_t cacheSizes[3] = {5, 10, 20};

    std::cout << "=== ОСНОВНОЙ ЭКСПЕРИМЕНТ (10 серий по 100 000 запросов) ===\n";
    std::cout << "-----------------------------------------------------------------------\n";
    std::cout << "| Тип запросов     | Кэш | Алгоритм | Без загрузки (%) | Ср. время (мс) |\n";
    std::cout << "-----------------------------------------------------------------------\n";
    std::cout << std::fixed << std::setprecision(2);

    // Проходим по двум типам последовательностей:
    // type = 1 равномерное распределение
    // type = 2 75% (файлы 1..10) / 25% (файлы 11..100)
    for (int type = 1; type <= 2; type++) {
        // Массивы для накопления сумм по 10 сериям 
        double fifoHitSum[3] = {0.0, 0.0, 0.0};
        double fifoTimeSum[3] = {0.0, 0.0, 0.0};
        double lruHitSum[3] = {0.0, 0.0, 0.0};
        double lruTimeSum[3] = {0.0, 0.0, 0.0};

        // Генерируем 10 последовательностей и КАЖДУЮ проверяем на всех настройках
        for (int seqIndex = 0; seqIndex < SEQUENCES_COUNT; seqIndex++) {
            std::vector<int> requests;
            if (type == 1) {
                requests = generateUniformSequence(SEQUENCE_LENGTH);
            } else {
                requests = generateHotColdSequence(SEQUENCE_LENGTH);
            }

            // Прогоняем текущую последовательность на размерах кэша 5, 10 и 20
            for (int s = 0; s < 3; s++) {
                RunStats fifoRes = testFIFO(requests, cacheSizes[s]);
                fifoHitSum[s] += fifoRes.hitPercent;
                fifoTimeSum[s] += fifoRes.avgTimeMs;

                RunStats lruRes = testLRU(requests, cacheSizes[s]);
                lruHitSum[s] += lruRes.hitPercent;
                lruTimeSum[s] += lruRes.avgTimeMs;
            }
        }

        // Выводим усреднённые по 10 сериям результаты 
        std::string typeName = (type == 1) ? "Тип 1 (равном.) " : "Тип 2 (75% / 25%)";

        for (int s = 0; s < 3; s++) {
            std::cout << "| " << typeName
                      << " | " << std::setw(3) << cacheSizes[s]
                      << " | FIFO     | " << std::setw(16) << (fifoHitSum[s] / SEQUENCES_COUNT)
                      << " | " << std::setw(14) << (fifoTimeSum[s] / SEQUENCES_COUNT) << " |\n";

            std::cout << "| " << typeName
                      << " | " << std::setw(3) << cacheSizes[s]
                      << " | LRU      | " << std::setw(16) << (lruHitSum[s] / SEQUENCES_COUNT)
                      << " | " << std::setw(14) << (lruTimeSum[s] / SEQUENCES_COUNT) << " |\n";
        }
        std::cout << "-----------------------------------------------------------------------\n";
    }
}