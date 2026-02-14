#pragma once
#include <vector>
#include <fstream>
#include <cmath>
#include <complex>
#include <algorithm>
#include <random>
#include <numeric>
#include <map>

typedef std::complex<double> base; // Определение типа для комплексных чисел

enum type_modulation { // Перечисление типов модуляции
	AM, // Амплитудная модуляция
	PM, // Фазовая модуляция
	FM  // Частотная модуляция
};

struct signal { // Структура для представления комплексного сигнала
	int N; // Количество отсчетов сигнала
	std::vector<double> I; // In-phase компонента (действительная часть)
	std::vector<double> Q; // Quadrature компонента (мнимая часть)
	std::vector<base> s; // Комплексный сигнал

	void resize(int n) { // Метод изменения размера всех компонент сигнала
		I.resize(n);
		Q.resize(n);
		s.resize(n);
	}

	void erase(int delay, int sample) { // Метод удаления части сигнала
		I = std::vector<double>(I.begin() + delay, I.begin() + delay + sample);
		Q = std::vector<double>(Q.begin() + delay, Q.begin() + delay + sample);
		s = std::vector<base>(s.begin() + delay, s.begin() + delay + sample);
	}

	int size() { // Метод получения размера сигнала
		return I.size();
	}

	std::vector<double> getSreal() { // Метод получения действительной части комплексного сигнала
		std::vector<double> res(s.size());
		for (int i = 0; i < res.size(); i++) {
			res[i] = s[i].real();
		}
		return res;
	}

	std::vector<double> getSimag() { // Метод получения мнимой части комплексного сигнала
		std::vector<double> res(s.size());
		for (int i = 0; i < res.size(); i++) {
			res[i] = s[i].imag();
		}
		return res;
	}

	signal operator+=(const signal& _s) { // Оператор конкатенации сигналов
		I.insert(I.end(), _s.I.begin(), _s.I.end());
		Q.insert(Q.end(), _s.Q.begin(), _s.Q.end());
		s.insert(s.end(), _s.s.begin(), _s.s.end());
		return *this;
	}
};

static std::vector<std::vector<double>> bitsToGold; // Статическая матрица последовательностей Голда

static std::map<std::vector<bool>, signal> bitsToGoldFilter; // Карта соответствия пар битов и фильтров Голда

static std::vector<std::vector<bool>> bitsSymbol({ // Матрица возможных пар битов (символов)
	{0, 0}, // Символ 00
	{1, 0}, // Символ 10
	{0, 1}, // Символ 01
	{1, 1}  // Символ 11
	}
);

const int ITERATIONS = 63; // Длина M-последовательности для 5-битного регистра (2^6-1=63)
const int NUM_GOLD_SEQUENCES = 4; // Количество генерируемых последовательностей Голда

std::vector<bool> generate_bits(int nbits); // Функция генерации случайных битов

void generate_chips_filter(int sample); // Функция генерации фильтров Голда на основе последовательностей

void fft(std::vector<base>& a, bool invert); // Функция быстрого преобразования Фурье (рекурсивная)

void correlation(signal s1, signal s2, double step, std::vector<double>& corr, std::vector<double>& t); // Функция вычисления корреляции

void normalizeSize(signal& s1, signal& s2); // Функция нормализации размеров сигналов до степени двойки

std::pair<double, double> findMax(std::vector<double> corr, std::vector<double> t, double delay); // Функция поиска максимума корреляции

void addNoise(signal s, double snr, signal& s_n); // Функция добавления шума к сигналу

// Функция для генерации M-последовательности
std::vector<bool> generateMSequence(std::vector<bool> initialValue, const std::vector<int>& polynomial, int iterations);

// Функция для генерации последовательностей Голда
std::vector<std::vector<double>> generateGoldSequences(const std::vector<bool>& M1, const std::vector<bool>& M2, int numSequences);

// Функция для вычисления автокорреляции
std::vector<double> computeAutocorrelation(const std::vector<double>& sequence);

// Функция для вычисления взаимной корреляции
std::vector<double> computeCrossCorrelation(const std::vector<double>& seq1, const std::vector<double>& seq2);

void createMapBitsToGold(std::vector<std::vector<double>>& outputGoldSequences); // Функция создания карты соответствия битов и последовательностей Голда

void draw_code_gold(); // Функция отрисовки кодов Голда (с помощью Python скрипта)

void computeCorrelationFilter(signal s, std::vector<std::vector<double>>& corr, std::vector<std::vector<double>>& t, double step); // Вычисление корреляции с фильтрами (с записью в файл)

void computeCorrelationFilterWithoutFile(signal s, std::vector<std::vector<double>>& corr, std::vector<std::vector<double>>& t, double step); // Вычисление корреляции с фильтрами (без записи в файл)

std::vector<bool> findBits(std::vector<std::vector<double>>& corr, int delta_sample, double porog); // Функция поиска битов по корреляционным функциям

class modulation { // Класс для модуляции и демодуляции сигналов
	std::vector<std::vector<double>> corr = std::vector<std::vector<double>>(NUM_GOLD_SEQUENCES, std::vector<double>()); // Корреляционные функции для 4 фильтров
	std::vector<std::vector<double>> t_corr = std::vector<std::vector<double>>(NUM_GOLD_SEQUENCES, std::vector<double>()); // Векторы времени для корреляций
	std::vector<double> t; // Вектор времени сигнала
	std::vector<double> edge_symbol; // Границы символов (временные метки)
	signal s; // Модулированный сигнал
	std::vector<bool> bits; // Исходные биты
	std::vector<bool> result_bits; // Демодулированные биты
	double fd; // Частота дискретизации (кГц)
	int nbits; // Количество битов в сообщении
	double bitrate; // Битовая скорость (бит/с)
	double duration_symbol; // Длительность одного символа (с)
	int sample; // Количество отсчетов на символ
	double snr; // Отношение сигнал/шум (дБ)

public:
	void setParam(double _fd, int _nbits, double _bitrate, double _snr); // Установка параметров модуляции

	void generate_t(); // Генерация вектора времени

	void modFM4(); // Модуляция FM4 (4-позиционная частотная манипуляция с кодами Голда)

	signal getS(); // Получение модулированного сигнала

	std::vector<double> getT(); // Получение вектора времени

	std::vector<double> getEdge(); // Получение границ символов

	double getDuration(); // Получение длительности сигнала

	std::string getBits(); // Получение строки исходных битов

	std::string getResultBits(); // Получение строки демодулированных битов

	std::string getDistinctBits(); // Получение строки различающихся битов (ошибок)

	int getErrorBits(); // Получение количества ошибочных битов

	double getPartError(); // Получение доли правильных символов

	void manipulation(); // Выполнение модуляции (генерация битов, модуляция, добавление шума)

	void demodulation(double porog); // Демодуляция сигнала (с записью в файл)

	void demodulationWithoutFile(double porog); // Демодуляция сигнала (без записи в файл)
	// Или лучше вернуть по ссылке (эффективнее):
	std::vector<std::vector<double>>& getCorrelations() { return corr; } // Получение корреляционных функций
	std::vector<std::vector<double>>& getCorrelationTimes() { return t_corr; } // Получение векторов времени для корреляций
};