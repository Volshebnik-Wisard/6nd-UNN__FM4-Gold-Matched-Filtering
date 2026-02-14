#include "pch.h"
#define _USE_MATH_DEFINES
#include "signalProccesser.h"
using namespace std;
#define M_PI 3.1415926535897932384626433832795
std::vector<bool> generate_bits(int nbits) // Функция генерации случайных битов
{
	vector<bool> bits(nbits); // Создание вектора битов
	std::random_device rd; // Создание случайного устройства
	std::mt19937 gen(rd()); // Создание генератора случайных чисел
	std::bernoulli_distribution dist(0.5); // Создание распределения Бернулли с вероятностью 0.5

	for (int i = 0; i < nbits; i++) { // Цикл по количеству битов
		bits[i] = dist(gen); // Генерация случайного бита
	}
	return bits; // Возврат вектора битов
}

void generate_chips_filter(int sample) // Функция генерации фильтров Голда
{
	int size = ITERATIONS / 2; // Вычисление размера половины последовательности
	std::vector<double> tempI(size); // Временный вектор для I компоненты
	std::vector<double> tempQ(size); // Временный вектор для Q компоненты
	signal temp; // Временный сигнал
	temp.resize(sample); // Изменение размера временного сигнала
	for (int g = 0; g < NUM_GOLD_SEQUENCES; g++) { // Цикл по всем последовательностям Голда
		for (int i = 0; i < size; i++) { // Цикл по половине последовательности
			tempI[i] = bitsToGold[g][2 * i]; // Заполнение I компоненты
			tempQ[i] = bitsToGold[g][2 * i + 1]; // Заполнение Q компоненты
		}
		int size_bit = sample / size; // Вычисление размера бита
		for (int i = 0; i < sample; i++) { // Цикл по всем отсчетам
			temp.I[i] = tempI[(i / size_bit) % size]; // Заполнение I компоненты временного сигнала
			temp.Q[i] = tempQ[(i / size_bit) % size]; // Заполнение Q компоненты временного сигнала
			temp.s[i] = base(temp.I[i], temp.Q[i]); // Создание комплексного числа
		}
		bitsToGoldFilter[bitsSymbol[g]] = temp; // Сохранение в карту
	}
}

void fft(std::vector<base>& a, bool invert) // Функция быстрого преобразования Фурье (рекурсивная реализация)
{
	int n = (int)a.size(); // Получение размера вектора
	if (n == 1)  return; // Базовый случай рекурсии

	vector<base> a0(n / 2), a1(n / 2); // Создание подвекторов
	for (int i = 0, j = 0; i < n; i += 2, ++j) { // Разделение вектора на четные и нечетные элементы
		a0[j] = a[i]; // Четные элементы
		a1[j] = a[i + 1]; // Нечетные элементы
	}
	fft(a0, invert); // Рекурсивный вызов для четных элементов
	fft(a1, invert); // Рекурсивный вызов для нечетных элементов

	double ang = 2 * M_PI / n * (invert ? -1 : 1); // Вычисление угла поворота
	base w(1), wn(cos(ang), sin(ang)); // Инициализация поворотных коэффициентов
	for (int i = 0; i < n / 2; ++i) { // Цикл по половине размера
		a[i] = a0[i] + w * a1[i]; // Вычисление БПФ
		a[i + n / 2] = a0[i] - w * a1[i]; // Вычисление БПФ
		if (invert) // Если обратное преобразование
			a[i] /= 2, a[i + n / 2] /= 2; // Нормировка
		w *= wn; // Обновление поворотного коэффициента
	}
}

void correlation(signal s1, signal s2, double step, std::vector<double>& corr, std::vector<double>& t) // Функция вычисления корреляции
{
	normalizeSize(s1, s2); // Нормализация размеров сигналов
	fft(s1.s, true); // Прямое БПФ первого сигнала
	fft(s2.s, true); // Прямое БПФ второго сигнала
	std::vector<base> result(s1.size()); // Создание вектора результата
	for (int i = 0; i < result.size(); i++) { // Цикл по всем элементам
		result[i] = s1.s[i] * std::conj(s2.s[i]); // Вычисление корреляции в частотной области
	}
	fft(result, false); // Обратное БПФ результата
	int center = s1.N; // Получение центра корреляции
	corr.resize(center); // Изменение размера вектора корреляции
	t.resize(center); // Изменение размера вектора времени

	for (int i = 0; i < center; i++) { // Цикл по центру корреляции
		corr[i] = (result[i] * std::conj(result[i])).real(); // Вычисление модуля корреляции
		t[i] = (double)i * step; // Вычисление времени
	}
}

void normalizeSize(signal& s1, signal& s2) // Функция нормализации размеров сигналов
{
	int size = 0; // Инициализация размера
	if (s1.size() >= s2.size()) { // Проверка размера первого сигнала
		size = s1.size(); // Установка размера
	}
	else { // Если второй сигнал больше
		size = s2.size(); // Установка размера
	}
	int pw2 = 1; // Инициализация степени двойки
	while (size > pow(2, pw2)) { // Поиск ближайшей степени двойки
		pw2++; // Увеличение степени
	}
	size = pow(2, pw2); // Вычисление размера как степени двойки
	s1.resize(size); // Изменение размера первого сигнала
	s2.resize(size); // Изменение размера второго сигнала
}

std::pair<double, double> findMax(std::vector<double> corr, std::vector<double> t, double delay) // Функция поиска максимума корреляции
{
	delay /= 1000; // Преобразование задержки в секунды
	int indexMax = std::max_element(corr.begin(), corr.end()) - corr.begin(); // Поиск индекса максимума
	double d_delay = 0.; // Инициализация относительной ошибки
	if (delay == 0) { // Если задержка равна нулю
		if (t[indexMax] != 0) { // Если время максимума не ноль
			d_delay = abs(delay - t[indexMax]) / t[indexMax]; // Вычисление относительной ошибки
		}
	}
	else { // Если задержка не ноль
		d_delay = abs(delay - t[indexMax]) * 100. / delay; // Вычисление процентной ошибки
	}
	return std::pair<double, double>(t[indexMax], d_delay); // Возврат пары значений
}

void addNoise(signal s, double snr, signal& s_n) // Функция добавления шума к сигналу
{
	s_n = s; // Копирование сигнала
	if (s_n.s.empty()) return; // Проверка на пустой сигнал

	std::random_device rd; // Создание случайного устройства
	std::mt19937 gen(rd()); // Создание генератора случайных чисел
	std::normal_distribution<double> dist(0.0, 1.0); // Создание нормального распределения

	double signal_power = 0.; // Инициализация мощности сигнала
	for (auto sample : s_n.s) { // Цикл по всем отсчетам сигнала
		signal_power += std::norm(sample); // Накопление мощности
	}
	signal_power /= s_n.N; // Вычисление средней мощности

	double snr_linear = std::pow(10.0, snr / 10.0); // Преобразование SNR в линейный масштаб
	double noise_power = signal_power / snr_linear; // Вычисление мощности шума
	double noise_stddev = std::sqrt(noise_power / 2.0); // Вычисление среднеквадратического отклонения шума

	for (int i = 0; i < s_n.N; i++) { // Цикл по всем отсчетам
		s_n.s[i] += base(dist(gen) * noise_stddev, // Добавление шума к действительной части
			dist(gen) * noise_stddev); // Добавление шума к мнимой части
	}
}

std::vector<bool> generateMSequence(std::vector<bool> initialValue, const std::vector<int>& polynomial, int iterations) // Функция генерации M-последовательности
{
	std::vector<bool> sequence; // Создание вектора последовательности

	for (int i = 0; i < iterations; ++i) { // Цикл по итерациям
		sequence.push_back(initialValue.back()); // Сохранение младшего бита

		bool newBit = false; // Инициализация нового бита
		for (int j = 0; j < polynomial.size(); j++) { // Цикл по полиному
			newBit ^= initialValue[polynomial[j]]; // Вычисление XOR
		}

		initialValue.pop_back(); // Удаление последнего элемента
		initialValue.insert(initialValue.begin(), newBit); // Вставка нового бита в начало
	}

	return sequence; // Возврат последовательности
}

std::vector<std::vector<double>> generateGoldSequences(const std::vector<bool>& M1, const std::vector<bool>& M2, int numSequences) // Функция генерации последовательностей Голда
{
	int length = M1.size(); // Получение длины последовательности
	std::vector<std::vector<double>> goldSequences(numSequences, std::vector<double>(length)); // Создание вектора последовательностей Голда

	for (int shift = 0; shift < numSequences; ++shift) { // Цикл по сдвигам
		for (int k = 0; k < length; ++k) { // Цикл по длине последовательности
			bool xorResult = M1[k] ^ M2[(k + shift) % length]; // Вычисление XOR
			goldSequences[shift][k] = xorResult ? -1 : +1; // Преобразование в биполярный вид
		}
	}

	return goldSequences; // Возврат последовательностей Голда
}

std::vector<double> computeAutocorrelation(const std::vector<double>& sequence) // Функция вычисления автокорреляции
{
	int length = sequence.size(); // Получение длины последовательности
	std::vector<double> autocorrelation(length); // Создание вектора автокорреляции

	for (int shift = 0; shift < length; ++shift) { // Цикл по сдвигам
		int sum = 0; // Инициализация суммы
		for (int i = 0; i < length; ++i) { // Цикл по элементам последовательности
			sum += sequence[i] * sequence[(i + shift) % length]; // Накопление суммы
		}
		autocorrelation[shift] = sum; // Сохранение значения автокорреляции
	}

	return autocorrelation; // Возврат автокорреляции
}

std::vector<double> computeCrossCorrelation(const std::vector<double>& seq1, const std::vector<double>& seq2) // Функция вычисления взаимной корреляции
{
	int length = seq1.size(); // Получение длины последовательности
	std::vector<double> crossCorrelation(length); // Создание вектора взаимной корреляции

	for (int shift = 0; shift < length; ++shift) { // Цикл по сдвигам
		int sum = 0; // Инициализация суммы
		for (int i = 0; i < length; ++i) { // Цикл по элементам последовательности
			sum += seq1[i] * seq2[(i + shift) % length]; // Накопление суммы
		}
		crossCorrelation[shift] = sum; // Сохранение значения взаимной корреляции
	}

	return crossCorrelation; // Возврат взаимной корреляции
}

void createMapBitsToGold(std::vector<std::vector<double>>& outputGoldSequences) // Функция создания карты соответствия битов и последовательностей Голда
{
	std::vector<int> poly1 = { 0, 5 }; // Полином 1 для генерации M-последовательности
	std::vector<int> poly2 = { 0, 1, 4, 5 }; // Полином 2 для генерации M-последовательности

	std::vector<bool> initial1({ 0, 0, 0, 0, 1, 1 }); // Начальное значение для регистра

	std::vector<bool> M1 = generateMSequence(initial1, poly1, ITERATIONS); // Генерация первой M-последовательности
	std::vector<bool> M2 = generateMSequence(initial1, poly2, ITERATIONS); // Генерация второй M-последовательности

	std::vector<std::vector<double>> goldSequences = generateGoldSequences(M1, M2, NUM_GOLD_SEQUENCES); // Генерация последовательностей Голда

	goldSequences[0].pop_back(); // Удаление последнего элемента для корректировки длины
	goldSequences[1].pop_back(); // Удаление последнего элемента
	goldSequences[2].pop_back(); // Удаление последнего элемента
	goldSequences[3].pop_back(); // Удаление последнего элемента

	outputGoldSequences = goldSequences; // передаём наружу
	bitsToGold = goldSequences; // сохраняем для внутреннего использования

	std::vector<double> t(ITERATIONS - 1); // Создание вектора времени
	for (int i = 0; i < ITERATIONS - 1; i++) { // Цикл по времени
		t[i] = i; // Установка значения времени
	}
	for (int i = 0; i < NUM_GOLD_SEQUENCES; i++) { // Цикл по всем последовательностям Голда
		auto autoCorr = computeAutocorrelation(goldSequences[i]); // Вычисление автокорреляции

		for (int j = i + 1; j < NUM_GOLD_SEQUENCES; j++) { // Цикл по оставшимся последовательностям
			auto crossCorr = computeCrossCorrelation(goldSequences[i], goldSequences[j]); // Вычисление взаимной корреляции

		}
	}
}

void draw_code_gold() // Функция отрисовки кодов Голда
{
	//WinExec("python drawing.py \"code gold 1.txt\" \"code gold 2.txt\" \"code gold 3.txt\" \"code gold 4.txt\"", SW_HIDE); // Запуск Python скрипта для отрисовки
}

void computeCorrelationFilter(signal s, std::vector<std::vector<double>>& corr, std::vector<std::vector<double>>& t, double step) // Функция вычисления корреляции с фильтрами (с записью в файл)
{
	for (int c = 0; c < NUM_GOLD_SEQUENCES; c++) { // Цикл по всем фильтрам Голда
		correlation(s, bitsToGoldFilter[bitsSymbol[c]], step, corr[c], t[c]); // Вычисление корреляции
	}
}

void computeCorrelationFilterWithoutFile(signal s, std::vector<std::vector<double>>& corr, std::vector<std::vector<double>>& t, double step) // Функция вычисления корреляции с фильтрами (без записи в файл)
{
	for (int c = 0; c < NUM_GOLD_SEQUENCES; c++) { // Цикл по всем фильтрам Голда
		correlation(s, bitsToGoldFilter[bitsSymbol[c]], step, corr[c], t[c]); // Вычисление корреляции
	}
}

std::vector<bool> findBits(std::vector<std::vector<double>>& corr, int delta_sample, double porog) // Функция поиска битов по корреляции
{
	std::vector<bool> result; // Создание вектора результата
	std::vector<double> combined_corr(corr[0].size()); // Создание вектора объединенной корреляции
	std::vector<double> temp(4); // Временный вектор для хранения 4 значений корреляции
	int indexMax = 0; // Инициализация индекса максимума
	for (int i = 0; i < corr[0].size(); i++) { // Цикл по всем отсчетам корреляции
		temp = std::vector<double>({ corr[0][i], corr[1][i], corr[2][i], corr[3][i] }); // Заполнение временного вектора
		indexMax = std::max_element(temp.begin(), temp.end()) - temp.begin(); // Поиск индекса максимума
		combined_corr[i] = corr[indexMax][i]; // Сохранение значения максимальной корреляции
	}
	indexMax = std::max_element(combined_corr.begin(), combined_corr.end()) - combined_corr.begin(); // Поиск глобального максимума
	porog *= combined_corr[indexMax]; // Вычисление порогового значения
	int count_delta = corr[0].size() / delta_sample; // Вычисление количества символов
	for (int i = 0; i < count_delta; i++) { // Цикл по символам
		indexMax = std::max_element(combined_corr.begin() + i * delta_sample, combined_corr.begin() + (i + 1) * delta_sample) - combined_corr.begin(); // Поиск максимума в интервале символа
		temp = std::vector<double>({ corr[0][indexMax], corr[1][indexMax], corr[2][indexMax], corr[3][indexMax] }); // Заполнение временного вектора
		indexMax = std::max_element(temp.begin(), temp.end()) - temp.begin(); // Поиск индекса максимума
		result.insert(result.end(), bitsSymbol[indexMax].begin(), bitsSymbol[indexMax].end()); // Добавление битов символа в результат
	}
	return result; // Возврат результата
}

void modulation::setParam(double _fd, int _nbits, double _bitrate, double _snr) // Метод установки параметров модуляции
{
	fd = _fd; // Установка частоты дискретизации
	nbits = _nbits; // Установка количества битов
	bitrate = _bitrate; // Установка битовой скорости
	duration_symbol = 2. / bitrate; // Вычисление длительности символа
	snr = _snr; // Установка SNR
	int sample_symbol = duration_symbol * fd * 1000; // Вычисление количества отсчетов на символ
	edge_symbol.resize(nbits / 2); // Изменение размера вектора границ символов
	if (sample != sample_symbol * nbits / 2) { // Проверка изменения количества отсчетов
		sample = sample_symbol * nbits / 2; // Установка нового количества отсчетов
		generate_t(); // Генерация временных отсчетов
	}
	s.resize(0); // Очистка сигнала
}

void modulation::generate_t() // Метод генерации временных отсчетов
{
	t.resize(sample); // Изменение размера вектора времени
	for (int i = 0; i < sample; i++) { // Цикл по всем отсчетам
		t[i] = i / (fd * 1000); // Вычисление времени
	}
}

void modulation::modFM4() // Метод модуляции FM4
{
	for (int i = 0; i < bits.size() / 2; i++) { // Цикл по символам (по 2 бита)
		s += bitsToGoldFilter[{ bits[2 * i], bits[2 * i + 1] }]; // Добавление фильтра Голда для символа
		edge_symbol[i] = t[s.size() - 1]; // Сохранение границы символа
	}
	s.N = s.size(); // Установка количества отсчетов сигнала
	edge_symbol.pop_back(); // Удаление последней границы (лишней)
}

signal modulation::getS() // Метод получения сигнала
{
	return s; // Возврат сигнала
}

std::vector<double> modulation::getT() // Метод получения временных отсчетов
{
	return t; // Возврат временных отсчетов
}

std::vector<double> modulation::getEdge() // Метод получения границ символов
{
	return edge_symbol; // Возврат границ символов
}

double modulation::getDuration() // Метод получения длительности сигнала
{
	return duration_symbol * nbits / 2; // Вычисление и возврат длительности
}

std::string modulation::getBits() // Метод получения строки исходных битов
{
	std::string str = ""; // Инициализация строки
	for (int i = 0; i < bits.size(); i++) { // Цикл по всем битам
		str += std::to_string(bits[i]); // Добавление бита в строку
	}
	return str; // Возврат строки
}

std::string modulation::getResultBits() // Метод получения строки результирующих битов
{
	std::string str = ""; // Инициализация строки
	for (int i = 0; i < result_bits.size(); i++) { // Цикл по всем результирующим битам
		str += std::to_string(result_bits[i]); // Добавление бита в строку
	}
	return str; // Возврат строки
}

std::string modulation::getDistinctBits() // Метод получения строки различающихся битов
{
	if (bits.size() != result_bits.size()) { // Проверка равенства размеров
		return "Разная длина последовательности бит!"; // Возврат сообщения об ошибке
	}
	std::string str = ""; // Инициализация строки
	for (int i = 0; i < result_bits.size(); i++) { // Цикл по всем битам
		str += std::to_string(result_bits[i] ^ bits[i]); // Вычисление XOR и добавление в строку
	}
	return str; // Возврат строки
}

int modulation::getErrorBits() // Метод получения количества ошибочных битов
{
	int size = bits.size() <= result_bits.size() ? bits.size() : result_bits.size(); // Определение минимального размера
	int error = 0; // Инициализация счетчика ошибок
	for (int i = 0; i < size / 2; i++) { // Цикл по символам (по 2 бита)
		if (result_bits[i] != bits[i] || result_bits[i + 1] != bits[i + 1]) // Проверка на ошибку в символе
			error++; // Увеличение счетчика ошибок
	}
	return error; // Возврат количества ошибок
}

double modulation::getPartError() // Метод получения доли ошибок
{
	return 1 - (double)getErrorBits() * 2 / nbits; // Вычисление и возврат доли правильных символов
}

void modulation::manipulation() // Метод манипуляции (модуляции) сигнала
{
	bits = generate_bits(nbits); // Генерация случайных битов
	modFM4(); // Модуляция FM4
	addNoise(s, snr, s); // Добавление шума к сигналу
}

void modulation::demodulation(double porog) // Метод демодуляции (с записью в файл)
{
	computeCorrelationFilter(s, corr, t_corr, 0.001 / fd); // Вычисление корреляции с фильтрами
	result_bits = findBits(corr, duration_symbol * fd * 1000, porog); // Поиск битов по корреляции
}

void modulation::demodulationWithoutFile(double porog) // Метод демодуляции (без записи в файл)
{
	computeCorrelationFilterWithoutFile(s, corr, t_corr, 0.001 / fd); // Вычисление корреляции с фильтрами без записи
	result_bits = findBits(corr, duration_symbol * fd * 1000, porog); // Поиск битов по корреляции
}