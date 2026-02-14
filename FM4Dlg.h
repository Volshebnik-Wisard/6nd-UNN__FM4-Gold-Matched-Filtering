#pragma once
#include "Drawer.h"
#include "signalProccesser.h"
#include <thread>
#include <mutex>

class CFM4Dlg : public CDialogEx // Класс диалогового окна, наследуемый от CDialogEx
{
public:
	CFM4Dlg(CWnd* pParent = nullptr); // Конструктор класса
	
#ifdef AFX_DESIGN_TIME // Условная компиляция для времени дизайна
	enum { IDD = IDD_FM4_DIALOG }; // Идентификатор диалогового окна
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX); // Функция обмена данными

protected:
	HICON m_hIcon; // Дескриптор иконки

	// Обработчики сообщений
	virtual BOOL OnInitDialog(); // Инициализация диалогового окна
	afx_msg void OnPaint(); // Отрисовка окна
	afx_msg HCURSOR OnQueryDragIcon(); // Запрос курсора для перетаскивания
	DECLARE_MESSAGE_MAP() // Объявление карты сообщений

public:
	Drawer drv1, drv2, drv3, drv4; // Объекты для рисования графиков (комплексные огибающие, корреляции и исследование)
	Drawer drv5, drv6, drv7, drv8; // Объекты для рисования последовательностей Голда
	Drawer drv9, drv10, drv11, drv12; // Объекты для рисования корреляций последовательностей Голда
	afx_msg void OnBnClickedOk(); // Обработчик нажатия кнопки OK
	afx_msg void OnBnClickedOneExperement(); // Обработчик нажатия кнопки одного эксперимента
	CString state_str; // Строка состояния для отображения информации
	double fd; // Частота дискретизации (в кГц)
	int nbits; // Количество битов в передаваемом сообщении
	double bitrate; // Битовая скорость (бит/с)
	double snr; // Отношение сигнал/шум (в дБ)
	double porog; // Порог для демодуляции (относительное значение)
	std::vector<double> p_snr; // Вектор значений SNR для исследования
	std::vector<double> p_err; // Вектор значений ошибок для исследования
	double min_snr; // Минимальное значение SNR для исследования
	double max_snr; // Максимальное значение SNR для исследования
	double step_snr; // Шаг изменения SNR при исследовании
	int n_gener; // Количество генераций для статистического усреднения
	afx_msg void OnBnClickedButtonResearch(); // Обработчик нажатия кнопки исследования
	CProgressCtrl progress; // Элемент управления прогресс-баром
	afx_msg void OnBnClickedButton2(); // Обработчик нажатия кнопки 2 (перерисовка)

	// Указатели на статические элементы для отображения графиков
	CStatic m_picComplexNoise;       // График 1: комплексная огибающая с шумом
	CStatic m_picComplexNoNoise;     // График 2: комплексная огибающая без шума
	CStatic m_picCorrelation;        // График 3: корреляционные функции
	CStatic m_picExperimentNoise;    // График 4: результаты исследования зависимости от SNR
	CStatic m_picGoldSequence1;      // График 5: последовательность Голда 1
	CStatic m_picGoldSequence2;      // График 6: последовательность Голда 2
	CStatic m_picGoldSequence3;      // График 7: последовательность Голда 3
	CStatic m_picGoldSequence4;      // График 8: последовательность Голда 4
	CStatic m_picGoldCorrelation1;   // График 9: корреляции для последовательности Голда 1
	CStatic m_picGoldCorrelation2;   // График 10: корреляции для последовательности Голда 2
	CStatic m_picGoldCorrelation3;   // График 11: корреляции для последовательности Голда 3
	CStatic m_picGoldCorrelation4;   // График 12: корреляции для последовательности Голда 4

	std::vector<std::vector<double>> goldSequences; // Матрица последовательностей Голда (4x63)

	// Методы отрисовки графиков последовательностей Голда
	void DrawGoldSequence(int index, CString name_x = L"", CString name_y = L""); // Отрисовка последовательности Голда по индексу
	void DrawGoldCorrelations(int index, CString name_x = L"", CString name_y = L""); // Отрисовка корреляций для последовательности Голда

	// Методы отрисовки графиков модуляции/демодуляции
	void DrawComplexNoise(signal s, std::vector<double> t, std::vector<double> edge); // Отрисовка комплексной огибающей с шумом
	void DrawComplexNoNoise(signal s, std::vector<double> t, std::vector<double> edge); // Отрисовка комплексной огибающей без шума
	void DrawCorrelationGraph(const std::vector<std::vector<double>>& corr,
		const std::vector<std::vector<double>>& t_corr); // Отрисовка корреляционных функций
	void DrawExperimentNoise(); // Отрисовка результатов исследования зависимости от SNR
	std::vector<double> GetTimeVector(); // Получение вектора времени для последовательностей Голда

	// Обработчик для исследования шума (будет вызываться после завершения)
	void OnResearchCompleted();
	afx_msg void OnBnClickedButtonResearch2(); // Обработчик нажатия кнопки исследования 2
};



void Start(CFM4Dlg* dlg); // Функция запуска исследования в отдельном потоке

void oneExperiment(double fd, int nbits, double bitrate, double snr, double porog, int Ngener, double& result, CProgressCtrl& progress, int n_point); // Функция одного эксперимента

static std::mutex mutex_progress; // Статический мьютекс для синхронизации прогресс-бара между потоками