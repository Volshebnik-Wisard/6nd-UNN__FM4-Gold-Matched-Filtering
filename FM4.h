
// FM4.h: главный файл заголовка для приложения PROJECT_NAME
//

#pragma once

#ifndef __AFXWIN_H__
	#error "включить pch.h до включения этого файла в PCH"
#endif

#include "resource.h"		// основные символы


// CFM4App:
// Сведения о реализации этого класса: FM4.cpp
//

class CFM4App : public CWinApp
{
public:
	CFM4App();

// Переопределение
public:
	virtual BOOL InitInstance();

// Реализация

	DECLARE_MESSAGE_MAP()
};

extern CFM4App theApp;
