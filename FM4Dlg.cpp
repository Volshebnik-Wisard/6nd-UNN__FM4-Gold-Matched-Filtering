#include "pch.h"
#define _USE_MATH_DEFINES
#undef min
#undef max
#include "framework.h"
#include "FM4.h"
#include "FM4Dlg.h"
#include "afxdialogex.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif


CFM4Dlg::CFM4Dlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_FM4_DIALOG, pParent)
	, state_str(_T("")) // Инициализация строки состояния пустой строкой
	, fd(1.1) // Инициализация частоты дискретизации (1.1 кГц)
	, nbits(10) // Инициализация количества битов (10 бит)
	, bitrate(10) // Инициализация битовой скорости (10 бит/с)
	, snr(0) // Инициализация отношения сигнал/шум (0 дБ)
	, porog(0.25) // Инициализация порога демодуляции (0.25 от максимума)
	, min_snr(-30) // Инициализация минимального SNR (-30 дБ)
	, max_snr(10) // Инициализация максимального SNR (10 дБ)
	, step_snr(1) // Инициализация шага изменения SNR (1 дБ)
	, n_gener(100) // Инициализация количества генераций (100 раз)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME); // Загрузка иконки приложения
}

void CFM4Dlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_STATE, state_str); // Связывание строки состояния с элементом IDC_STATE
	DDX_Text(pDX, IDC_EDIT1, fd); // Связывание частоты дискретизации с элементом IDC_EDIT1
	DDX_Text(pDX, IDC_EDIT2, nbits); // Связывание количества битов с элементом IDC_EDIT2
	DDX_Text(pDX, IDC_EDIT3, bitrate); // Связывание битовой скорости с элементом IDC_EDIT3
	DDX_Text(pDX, IDC_EDIT4, snr); // Связывание SNR с элементом IDC_EDIT4
	DDX_Text(pDX, IDC_EDIT5, porog); // Связывание порога с элементом IDC_EDIT5
	DDX_Text(pDX, IDC_EDIT6, min_snr); // Связывание минимального SNR с элементом IDC_EDIT6
	DDX_Text(pDX, IDC_EDIT7, max_snr); // Связывание максимального SNR с элементом IDC_EDIT7
	DDX_Text(pDX, IDC_EDIT8, step_snr); // Связывание шага SNR с элементом IDC_EDIT8
	DDX_Text(pDX, IDC_EDIT9, n_gener); // Связывание количества генераций с элементом IDC_EDIT9
	DDX_Control(pDX, IDC_PROGRESS1, progress); // Связывание прогресс-бара с элементом IDC_PROGRESS1
	DDX_Control(pDX, IDC_GRAPH1, m_picComplexNoise); // Связывание статического элемента для графика 1
	DDX_Control(pDX, IDC_GRAPH2, m_picComplexNoNoise); // Связывание статического элемента для графика 2
	DDX_Control(pDX, IDC_GRAPH3, m_picCorrelation); // Связывание статического элемента для графика 3
	DDX_Control(pDX, IDC_GRAPH4, m_picExperimentNoise); // Связывание статического элемента для графика 4
	DDX_Control(pDX, IDC_GRAPH5, m_picGoldSequence1); // Связывание статического элемента для графика 5
	DDX_Control(pDX, IDC_GRAPH6, m_picGoldSequence2); // Связывание статического элемента для графика 6
	DDX_Control(pDX, IDC_GRAPH7, m_picGoldSequence3); // Связывание статического элемента для графика 7
	DDX_Control(pDX, IDC_GRAPH8, m_picGoldSequence4); // Связывание статического элемента для графика 8
	DDX_Control(pDX, IDC_GRAPH9, m_picGoldCorrelation1); // Связывание статического элемента для графика 9
	DDX_Control(pDX, IDC_GRAPH10, m_picGoldCorrelation2); // Связывание статического элемента для графика 10
	DDX_Control(pDX, IDC_GRAPH11, m_picGoldCorrelation3); // Связывание статического элемента для графика 11
	DDX_Control(pDX, IDC_GRAPH12, m_picGoldCorrelation4); // Связывание статического элемента для графика 12
}

BEGIN_MESSAGE_MAP(CFM4Dlg, CDialogEx)
	ON_WM_PAINT() // Обработчик сообщения WM_PAINT для отрисовки окна
	ON_WM_QUERYDRAGICON() // Обработчик сообщения WM_QUERYDRAGICON для иконки перетаскивания
	ON_BN_CLICKED(IDOK, &CFM4Dlg::OnBnClickedOk) // Обработчик нажатия кнопки OK
	ON_BN_CLICKED(ID_ONE_EXPEREMENT, &CFM4Dlg::OnBnClickedOneExperement) // Обработчик нажатия кнопки одного эксперимента
	ON_BN_CLICKED(IDC_BUTTON_RESEARCH, &CFM4Dlg::OnBnClickedButtonResearch) // Обработчик нажатия кнопки исследования
	ON_BN_CLICKED(IDC_BUTTON_RESEARCH2, &CFM4Dlg::OnBnClickedButtonResearch2) // Обработчик нажатия кнопки исследования 2
END_MESSAGE_MAP()

BOOL CFM4Dlg::OnInitDialog()
{
	CDialogEx::OnInitDialog(); // Вызов родительского метода инициализации

	SetIcon(m_hIcon, TRUE); // Установка большой иконки
	SetIcon(m_hIcon, FALSE); // Установка маленькой иконки
	drv1.Create(GetDlgItem(IDC_GRAPH1)->GetSafeHwnd()); // Создание объекта рисования для графика 1
	drv2.Create(GetDlgItem(IDC_GRAPH2)->GetSafeHwnd()); // Создание объекта рисования для графика 2
	drv3.Create(GetDlgItem(IDC_GRAPH3)->GetSafeHwnd()); // Создание объекта рисования для графика 3
	drv4.Create(GetDlgItem(IDC_GRAPH4)->GetSafeHwnd()); // Создание объекта рисования для графика 4
	drv5.Create(GetDlgItem(IDC_GRAPH5)->GetSafeHwnd()); // Создание объекта рисования для графика 5
	drv6.Create(GetDlgItem(IDC_GRAPH6)->GetSafeHwnd()); // Создание объекта рисования для графика 6
	drv7.Create(GetDlgItem(IDC_GRAPH7)->GetSafeHwnd()); // Создание объекта рисования для графика 7
	drv8.Create(GetDlgItem(IDC_GRAPH8)->GetSafeHwnd()); // Создание объекта рисования для графика 8
	drv9.Create(GetDlgItem(IDC_GRAPH9)->GetSafeHwnd()); // Создание объекта рисования для графика 9
	drv10.Create(GetDlgItem(IDC_GRAPH10)->GetSafeHwnd()); // Создание объекта рисования для графика 10
	drv11.Create(GetDlgItem(IDC_GRAPH11)->GetSafeHwnd()); // Создание объекта рисования для графика 11
	drv12.Create(GetDlgItem(IDC_GRAPH12)->GetSafeHwnd()); // Создание объекта рисования для графика 12
	progress.SetRange(0, 100); // Установка диапазона прогресс-бара (0-100%)
	progress.SetPos(0); // Установка начальной позиции прогресс-бара в 0%
	createMapBitsToGold(goldSequences); // Создание карты соответствия битов и последовательностей Голда
	return TRUE; // Возврат TRUE для указания успешной инициализации
}

void CFM4Dlg::OnPaint()
{
	if (IsIconic()) // Если окно свернуто в иконку
	{
		CPaintDC dc(this); // Создание контекста устройства для рисования

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0); // Сообщение для стирания фона иконки

		int cxIcon = GetSystemMetrics(SM_CXICON); // Получение ширины системной иконки
		int cyIcon = GetSystemMetrics(SM_CYICON); // Получение высоты системной иконки
		CRect rect; // Создание прямоугольника для клиентской области
		GetClientRect(&rect); // Получение размеров клиентской области
		int x = (rect.Width() - cxIcon + 1) / 2; // Вычисление X-координаты для центрирования иконки
		int y = (rect.Height() - cyIcon + 1) / 2; // Вычисление Y-координаты для центрирования иконки

		dc.DrawIcon(x, y, m_hIcon); // Рисование иконки по вычисленным координатам
	}
	else // Если окно нормального размера
	{
		CDialogEx::OnPaint(); // Вызов родительского метода отрисовки
	}
}

HCURSOR CFM4Dlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon); // Возврат курсора для перетаскивания окна
}

// Новый метод для получения вектора времени:
std::vector<double> CFM4Dlg::GetTimeVector()
{
	std::vector<double> t(goldSequences[0].size()); // Создание вектора времени размером с последовательность Голда
	for (size_t i = 0; i < t.size(); i++) { // Заполнение вектора времени значениями индексов
		t[i] = static_cast<double>(i); // Преобразование индекса в double
	}
	return t; // Возврат вектора времени
}

// Метод отрисовки последовательности Голда:
void CFM4Dlg::DrawGoldSequence(int index, CString name_x, CString name_y)
{
	if (index < 0 || index >= goldSequences.size() || goldSequences[index].empty()) { // Проверка корректности индекса и наличия данных
		return; // Выход, если индекс некорректен или данные отсутствуют
	}

	std::vector<double> t = GetTimeVector(); // Получение вектора времени
	std::vector<double>& sequence = goldSequences[index]; // Получение ссылки на последовательность Голда по индексу

	// Находим min/max для масштабирования
	double min_val = *std::min_element(sequence.begin(), sequence.end()); // Нахождение минимального значения в последовательности
	double max_val = *std::max_element(sequence.begin(), sequence.end()); // Нахождение максимального значения в последовательности

	// Выбираем соответствующий Drawer (drv5-drv8 для последовательностей)
	switch (index) { // Выбор объекта рисования в зависимости от индекса
	case 0: drv5.Draw(sequence, min_val, max_val, t, 0, t.back(), 'R', name_x, name_y); break; // Отрисовка последовательности 1 красным цветом
	case 1: drv6.Draw(sequence, min_val, max_val, t, 0, t.back(), 'R', name_x, name_y); break; // Отрисовка последовательности 2 красным цветом
	case 2: drv7.Draw(sequence, min_val, max_val, t, 0, t.back(), 'R', name_x, name_y); break; // Отрисовка последовательности 3 красным цветом
	case 3: drv8.Draw(sequence, min_val, max_val, t, 0, t.back(), 'R', name_x, name_y); break; // Отрисовка последовательности 4 красным цветом
	}
}

// Метод отрисовки корреляций:
void CFM4Dlg::DrawGoldCorrelations(int index, CString name_x, CString name_y)
{
	if (index < 0 || index >= goldSequences.size() || goldSequences[index].empty()) { // Проверка корректности индекса и наличия данных
		return; // Выход, если индекс некорректен или данные отсутствуют
	}

	std::vector<double> t = GetTimeVector(); // Получение вектора времени

	// Вычисляем корреляции
	std::vector<double> autocorr = computeAutocorrelation(goldSequences[index]); // Вычисление автокорреляционной функции

	// Находим общий min/max для всех графиков на этом PictureControl
	double min_val = *std::min_element(autocorr.begin(), autocorr.end()); // Нахождение минимального значения автокорреляции
	double max_val = *std::max_element(autocorr.begin(), autocorr.end()); // Нахождение максимального значения автокорреляции

	// Выбираем Drawer и метод отрисовки в зависимости от индекса
	switch (index) { // Выбор метода отрисовки в зависимости от индекса последовательности
	case 0: // Последовательность 1: Draw4() - автокорреляция + кросскорреляции с 2,3,4
	{
		std::vector<double> cross12 = computeCrossCorrelation(goldSequences[0], goldSequences[1]); // Вычисление взаимной корреляции между посл. 1 и 2
		std::vector<double> cross13 = computeCrossCorrelation(goldSequences[0], goldSequences[2]); // Вычисление взаимной корреляции между посл. 1 и 3
		std::vector<double> cross14 = computeCrossCorrelation(goldSequences[0], goldSequences[3]); // Вычисление взаимной корреляции между посл. 1 и 4

		// Обновляем min/max с учётом всех графиков
		min_val = std::min(min_val, *std::min_element(cross12.begin(), cross12.end())); // Обновление минимального значения с учетом cross12
		min_val = std::min(min_val, *std::min_element(cross13.begin(), cross13.end())); // Обновление минимального значения с учетом cross13
		min_val = std::min(min_val, *std::min_element(cross14.begin(), cross14.end())); // Обновление минимального значения с учетом cross14

		max_val = std::max(max_val, *std::max_element(cross12.begin(), cross12.end())); // Обновление максимального значения с учетом cross12
		max_val = std::max(max_val, *std::max_element(cross13.begin(), cross13.end())); // Обновление максимального значения с учетом cross13
		max_val = std::max(max_val, *std::max_element(cross14.begin(), cross14.end())); // Обновление максимального значения с учетом cross14

		drv9.Draw4(autocorr, min_val, max_val, t, 0, t.back(), 'R', // Отрисовка 4 графиков: автокорреляция и 3 взаимные корреляции
			cross12, t, 'G', // Зеленый - корреляция с последовательностью 2
			cross13, t, 'B', // Синий - корреляция с последовательностью 3
			cross14, t, 'O', // Оранжевый - корреляция с последовательностью 4
			name_x, name_y);
		break;
	}
	case 1: // Последовательность 2: Draw3() - автокорреляция + кросскорреляции с 3,4
	{
		std::vector<double> cross23 = computeCrossCorrelation(goldSequences[1], goldSequences[2]); // Вычисление взаимной корреляции между посл. 2 и 3
		std::vector<double> cross24 = computeCrossCorrelation(goldSequences[1], goldSequences[3]); // Вычисление взаимной корреляции между посл. 2 и 4

		min_val = std::min(min_val, *std::min_element(cross23.begin(), cross23.end())); // Обновление минимального значения с учетом cross23
		min_val = std::min(min_val, *std::min_element(cross24.begin(), cross24.end())); // Обновление минимального значения с учетом cross24

		max_val = std::max(max_val, *std::max_element(cross23.begin(), cross23.end())); // Обновление максимального значения с учетом cross23
		max_val = std::max(max_val, *std::max_element(cross24.begin(), cross24.end())); // Обновление максимального значения с учетом cross24

		drv10.Draw3(autocorr, min_val, max_val, t, 0, t.back(), 'R', // Отрисовка 3 графиков: автокорреляция и 2 взаимные корреляции
			cross23, t, 'G', // Зеленый - корреляция с последовательностью 3
			cross24, t, 'B', // Синий - корреляция с последовательностью 4
			name_x, name_y);
		break;
	}
	case 2: // Последовательность 3: Draw2() - автокорреляция + кросскорреляция с 4
	{
		std::vector<double> cross34 = computeCrossCorrelation(goldSequences[2], goldSequences[3]); // Вычисление взаимной корреляции между посл. 3 и 4

		min_val = std::min(min_val, *std::min_element(cross34.begin(), cross34.end())); // Обновление минимального значения с учетом cross34
		max_val = std::max(max_val, *std::max_element(cross34.begin(), cross34.end())); // Обновление максимального значения с учетом cross34

		drv11.Draw2(autocorr, min_val, max_val, t, 0, t.back(), 'R', // Отрисовка 2 графиков: автокорреляция и 1 взаимная корреляция
			cross34, t, 'G', // Зеленый - корреляция с последовательностью 4
			name_x, name_y);
		break;
	}
	case 3: // Последовательность 4: Draw() - только автокорреляция
	{
		drv12.Draw(autocorr, min_val, max_val, t, 0, t.back(), 'R', name_x, name_y); // Отрисовка только автокорреляционной функции
		break;
	}
	}
}


void CFM4Dlg::OnBnClickedOk() // Обработчик нажатия кнопки OK
{
	//draw_code_gold(); // Отрисовка кодов Голда (закомментировано)
	for (int i = 0; i < 4; i++) { // Цикл по всем 4 последовательностям Голда
		DrawGoldSequence(i, L"Индекс", L"Значение"); // Отрисовка последовательности Голда
		DrawGoldCorrelations(i, L"Сдвиг", L"Корреляция"); // Отрисовка корреляционных функций
	}
}

// Метод для отрисовки комплексной огибающей с шумом (GRAPH1)
void CFM4Dlg::DrawComplexNoise(signal s, std::vector<double> t, std::vector<double> edge)
{
	if (t.empty() || s.getSreal().empty()) return; // Проверка наличия данных для отрисовки

	std::vector<double> real_part = s.getSreal(); // Получение действительной части комплексной огибающей
	std::vector<double> imag_part = s.getSimag(); // Получение мнимой части комплексной огибающей

	// Находим min/max для масштабирования (исправленный синтаксис)
	auto min_real_it = std::min_element(real_part.begin(), real_part.end()); // Итератор на минимальное значение действительной части
	auto max_real_it = std::max_element(real_part.begin(), real_part.end()); // Итератор на максимальное значение действительной части
	auto min_imag_it = std::min_element(imag_part.begin(), imag_part.end()); // Итератор на минимальное значение мнимой части
	auto max_imag_it = std::max_element(imag_part.begin(), imag_part.end()); // Итератор на максимальное значение мнимой части

	double min_real = (min_real_it != real_part.end()) ? *min_real_it : 0; // Получение минимального значения действительной части
	double max_real = (max_real_it != real_part.end()) ? *max_real_it : 0; // Получение максимального значения действительной части
	double min_imag = (min_imag_it != imag_part.end()) ? *min_imag_it : 0; // Получение минимального значения мнимой части
	double max_imag = (max_imag_it != imag_part.end()) ? *max_imag_it : 0; // Получение максимального значения мнимой части

	double min_val = std::min(min_real, min_imag); // Общее минимальное значение для масштабирования
	double max_val = std::max(max_real, max_imag); // Общее максимальное значение для масштабирования

	// Используем Draw2() для двух компонент
	drv1.Draw2(real_part, min_val, max_val, t, t.front(), t.back(), 'R', // Отрисовка действительной части красным цветом
		imag_part, t, 'G', // Отрисовка мнимой части зеленым цветом
		L"Время, с", L"Амплитуда"); // Подписи осей
}

// Метод для отрисовки комплексной огибающей без шума (GRAPH2)
void CFM4Dlg::DrawComplexNoNoise(signal s, std::vector<double> t, std::vector<double> edge)
{
	if (t.empty() || s.I.empty()) return; // Проверка наличия данных для отрисовки

	// Находим min/max (исправленный синтаксис)
	auto min_I_it = std::min_element(s.I.begin(), s.I.end()); // Итератор на минимальное значение I-компоненты
	auto max_I_it = std::max_element(s.I.begin(), s.I.end()); // Итератор на максимальное значение I-компоненты
	auto min_Q_it = std::min_element(s.Q.begin(), s.Q.end()); // Итератор на минимальное значение Q-компоненты
	auto max_Q_it = std::max_element(s.Q.begin(), s.Q.end()); // Итератор на максимальное значение Q-компоненты

	double min_I = (min_I_it != s.I.end()) ? *min_I_it : 0; // Получение минимального значения I-компоненты
	double max_I = (max_I_it != s.I.end()) ? *max_I_it : 0; // Получение максимального значения I-компоненты
	double min_Q = (min_Q_it != s.Q.end()) ? *min_Q_it : 0; // Получение минимального значения Q-компоненты
	double max_Q = (max_Q_it != s.Q.end()) ? *max_Q_it : 0; // Получение максимального значения Q-компоненты

	double min_val = std::min(min_I, min_Q); // Общее минимальное значение для масштабирования
	double max_val = std::max(max_I, max_Q); // Общее максимальное значение для масштабирования

	// Используем Draw2() для I и Q компонент
	drv2.Draw2(s.I, min_val, max_val, t, t.front(), t.back(), 'R', // Отрисовка I-компоненты красным цветом
		s.Q, t, 'G', // Отрисовка Q-компоненты зеленым цветом
		L"Время, с", L"Амплитуда"); // Подписи осей
}

// Метод для отрисовки корреляций (GRAPH3)
void CFM4Dlg::DrawCorrelationGraph(const std::vector<std::vector<double>>& corr,
	const std::vector<std::vector<double>>& t_corr)
{
	if (corr.empty() || corr[0].empty() || t_corr.empty()) return; // Проверка наличия данных для отрисовки

	// Находим глобальные min/max для всех 4 корреляций
	double min_val = corr[0][0]; // Инициализация минимального значения первым элементом
	double max_val = corr[0][0]; // Инициализация максимального значения первым элементом

	for (int i = 0; i < 4; i++) { // Цикл по всем 4 корреляционным функциям
		if (!corr[i].empty()) { // Проверка, что корреляционная функция не пуста
			auto min_i_it = std::min_element(corr[i].begin(), corr[i].end()); // Итератор на минимальное значение i-й корреляции
			auto max_i_it = std::max_element(corr[i].begin(), corr[i].end()); // Итератор на максимальное значение i-й корреляции

			if (min_i_it != corr[i].end()) min_val = std::min(min_val, *min_i_it); // Обновление общего минимального значения
			if (max_i_it != corr[i].end()) max_val = std::max(max_val, *max_i_it); // Обновление общего максимального значения
		}
	}

	// Создаем копии, так как Draw4 ожидает неконстантные ссылки
	std::vector<double> corr0 = corr[0]; // Копия корреляционной функции для последовательности 1
	std::vector<double> corr1 = corr[1]; // Копия корреляционной функции для последовательности 2
	std::vector<double> corr2 = corr[2]; // Копия корреляционной функции для последовательности 3
	std::vector<double> corr3 = corr[3]; // Копия корреляционной функции для последовательности 4
	std::vector<double> t0 = t_corr[0]; // Копия вектора времени для корреляции 1
	std::vector<double> t1 = t_corr[1]; // Копия вектора времени для корреляции 2
	std::vector<double> t2 = t_corr[2]; // Копия вектора времени для корреляции 3
	std::vector<double> t3 = t_corr[3]; // Копия вектора времени для корреляции 4

	// Используем Draw4() для 4 корреляций
	drv3.Draw4(corr0, min_val, max_val, t0, t0.front(), t0.back(), 'R', // Отрисовка корреляции 1 красным цветом
		corr1, t1, 'G', // Отрисовка корреляции 2 зеленым цветом
		corr2, t2, 'B', // Отрисовка корреляции 3 синим цветом
		corr3, t3, 'O', // Отрисовка корреляции 4 оранжевым цветом
		L"Время, с", L"Корреляция"); // Подписи осей
}

// Метод для отрисовки исследования шума (GRAPH4)
void CFM4Dlg::DrawExperimentNoise()
{
	if (p_snr.empty() || p_err.empty()) return; // Проверка наличия данных для отрисовки

	// Находим min/max для масштабирования (исправленный синтаксис)
	auto min_snr_it = std::min_element(p_snr.begin(), p_snr.end()); // Итератор на минимальное значение SNR
	auto max_snr_it = std::max_element(p_snr.begin(), p_snr.end()); // Итератор на максимальное значение SNR
	auto min_err_it = std::min_element(p_err.begin(), p_err.end()); // Итератор на минимальное значение ошибки
	auto max_err_it = std::max_element(p_err.begin(), p_err.end()); // Итератор на максимальное значение ошибки

	double min_snr_val = (min_snr_it != p_snr.end()) ? *min_snr_it : 0; // Получение минимального значения SNR
	double max_snr_val = (max_snr_it != p_snr.end()) ? *max_snr_it : 0; // Получение максимального значения SNR
	double min_err = (min_err_it != p_err.end()) ? *min_err_it : 0; // Получение минимального значения ошибки
	double max_err = (max_err_it != p_err.end()) ? *max_err_it : 0; // Получение максимального значения ошибки

	// Используем Draw() для одного графика
	drv4.Draw(p_err, min_err, max_err, p_snr, min_snr_val, max_snr_val, // Отрисовка графика зависимости ошибки от SNR
		'R', L"SNR, дБ", L"Вероятность"); // Красный цвет, подписи осей: SNR в дБ и вероятность ошибки
}


void CFM4Dlg::OnBnClickedOneExperement()
{
	UpdateData(); // Обновление данных из элементов управления диалога
	generate_chips_filter(2. / bitrate * fd * 1000); // Генерация фильтров Голда для заданных параметров
	modulation manipulation; // Создание объекта модуляции/демодуляции
	manipulation.setParam(fd, nbits, bitrate, snr); // Установка параметров модуляции
	manipulation.manipulation(); // Выполнение модуляции сигнала
	auto s = manipulation.getS(); // Получение модулированного сигнала
	auto t = manipulation.getT(); // Получение вектора времени
	auto edge = manipulation.getEdge(); // Получение границ символов

	// 1. Отрисовываем графики комплексной огибающей
	DrawComplexNoise(s, t, edge);      // GRAPH1: Комплексная огибающая с шумом
	DrawComplexNoNoise(s, t, edge);    // GRAPH2: Комплексная огибающая без шума

	// 2. Демодуляция
	manipulation.demodulation(porog); // Демодуляция сигнала с заданным порогом

	// 3. Отрисовываем график корреляций
	DrawCorrelationGraph(manipulation.getCorrelations(),
		manipulation.getCorrelationTimes()); // GRAPH3: Корреляционные функции

	// 4. Вывод результатов
	auto bits = manipulation.getBits(); // Получение исходных битов в виде строки
	auto result_bits = manipulation.getResultBits(); // Получение демодулированных битов в виде строки
	auto error = manipulation.getErrorBits(); // Получение количества ошибочных битов

	bits = "Input bits: " + bits + " ;\nOutput bits: " + result_bits + " ;\nCount error: " + std::to_string(error); // Формирование строки результата
	state_str = CString(bits.c_str()); // Преобразование строки в CString

	UpdateData(FALSE); // Обновление элементов управления диалога данными из переменных
}

void Start(CFM4Dlg* dlg) // Функция запуска исследования в отдельном потоке
{
	dlg->progress.SetPos(0); // Сброс прогресс-бара в начальное положение
	int num_threads = 6; // Количество потоков для параллельного выполнения
	int n_point = (dlg->max_snr + 1 - dlg->min_snr) / dlg->step_snr; // Вычисление количества точек исследования (по SNR)
	dlg->p_snr.resize(n_point); // Изменение размера вектора SNR под количество точек
	dlg->p_err.resize(n_point); // Изменение размера вектора ошибок под количество точек
	std::vector<std::thread> threads(num_threads); // Создание вектора потоков
	generate_chips_filter(2. / dlg->bitrate * dlg->fd * 1000); // Генерация фильтров Голда для заданных параметров
	for (int i = 0; i < n_point; i++) { // Цикл по всем точкам исследования
		for (int j = 0; j < num_threads; j++) { // Цикл по потокам для параллельного выполнения
			if (i + j >= n_point) { // Проверка выхода за границы массива точек
				break; // Прерывание внутреннего цикла
			}

			dlg->p_snr[i + j] = dlg->min_snr + (i + j) * dlg->step_snr; // Вычисление значения SNR для текущей точки
			threads[j] = std::thread( // Создание потока для выполнения одного эксперимента
				oneExperiment, // Функция для выполнения в потоке
				dlg->fd, // Передача частоты дискретизации
				dlg->nbits, // Передача количества битов
				dlg->bitrate, // Передача битовой скорости
				dlg->p_snr[i + j], // Передача значения SNR для текущей точки
				dlg->porog, // Передача порога демодуляции
				dlg->n_gener, // Передача количества генераций для усреднения
				std::ref(dlg->p_err[i + j]), // Передача ссылки на элемент вектора ошибок
				std::ref(dlg->progress), // Передача ссылки на прогресс-бар
				n_point // Передача общего количества точек исследования
			);
		}

		for (int j = 0; j < num_threads; j++) { // Цикл ожидания завершения всех запущенных потоков
			if (threads[j].joinable()) { // Проверка, можно ли присоединить поток
				threads[j].join(); // Присоединение потока (ожидание его завершения)
			}
		}

		i += num_threads - 1; // Увеличение индекса на количество обработанных точек за итерацию
		dlg->progress.SetPos((double)(i + 1) * 100 / n_point); // Обновление позиции прогресс-бара
	}
	dlg->progress.SetPos(100); // Установка прогресс-бара в 100% по завершении исследования
	//WinExec("python drawing.py research.txt", SW_HIDE); // Запуск Python скрипта для отрисовки (закомментировано)
}

void oneExperiment(double fd, int nbits, double bitrate, double snr, double porog, int Ngener, double& result, CProgressCtrl& progress, int n_point) // Функция одного эксперимента
{
	result = 0; // Инициализация результата (доли правильных символов)
	int pos = 0; // Инициализация позиции прогресс-бара
	modulation manipulation; // Создание объекта модуляции/демодуляции
	for (int i = 0; i < Ngener; i++) { // Цикл по количеству генераций для статистического усреднения
		manipulation.setParam(fd, nbits, bitrate, snr); // Установка параметров модуляции
		manipulation.manipulation(); // Выполнение модуляции сигнала
		manipulation.demodulationWithoutFile(porog); // Выполнение демодуляции без записи в файл
		result += manipulation.getPartError(); // Накопление результата (доли правильных символов)
		if (Ngener % 20 == 0) { // Проверка условия обновления прогресс-бара (каждые 20 итераций)
			mutex_progress.lock(); // Блокировка мьютекса для синхронизации доступа к прогресс-бару
			pos = progress.GetPos(); // Получение текущей позиции прогресс-бара
			pos += (double)100 / (Ngener * n_point); // Вычисление приращения позиции
			progress.SetPos(pos); // Установка новой позиции прогресс-бара
			mutex_progress.unlock(); // Разблокировка мьютекса
		}
	}
	result /= Ngener; // Вычисление среднего значения доли правильных символов
}

void CFM4Dlg::OnBnClickedButtonResearch()
{
	UpdateData(); // Обновление данных из элементов управления диалога
	std::thread t(Start, this); // Создание потока для выполнения исследования
	t.detach(); // Отсоединение потока (запуск в фоновом режиме)
}

void CFM4Dlg::OnBnClickedButtonResearch2()
{
	DrawExperimentNoise(); // Отрисовка результатов исследования зависимости от SNR
}