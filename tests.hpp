#pragma once

#include <cstddef>
#include <vector>

const int TOTAL_FILES = 100;       // файлы с номерами от 1 до 100
const int HIT_TIME_MS = 1;         // обращение, если файл уже в кэше (мс)
const int MISS_TIME_MS = 20;       // обращение + загрузка, если файла нет (мс)
const int SEQUENCES_COUNT = 10;    // количество последовательностей каждого типа
const int SEQUENCE_LENGTH = 100000;// длина одной последовательности запросов

// Результат одного прогона последовательности через кэш
struct RunStats {
    double hitPercent; // процент запросов, выполненных без загрузки (%)
    double avgTimeMs;  // среднее время одного обращения (мс)
};

// 1. Генераторы двух типов последовательностей
std::vector<int> generateUniformSequence(int length);
std::vector<int> generateHotColdSequence(int length);

// 2. Проверка одной последовательности на конкретном алгоритме и размере кэша
RunStats testFIFO(const std::vector<int>& requests, size_t cacheSize);
RunStats testLRU(const std::vector<int>& requests, size_t cacheSize);

// 3. Демонстрация на короткой последовательности (из "Требований к результату")
void runShortDemo();

// 4. Основной эксперимент: 2 типа x 3 размера кэша x 2 алгоритма = 12 сочетаний
void runFullExperiment();